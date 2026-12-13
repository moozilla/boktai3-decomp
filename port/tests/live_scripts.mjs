import test from 'node:test';
import assert from 'node:assert/strict';
import { createPollLog, ROW_BYTES } from '../web/poll-log.mjs';
import { liveText } from '../web/live-text.mjs';
import { createTake } from '../web/input-take.mjs';
import { liveScripts } from '../web/live-scripts.mjs';
import { changedLines, traceEntrance } from '../../tools/studio/play/placement.mjs';

function hooks() {
  const callbacks = new Map();
  const enter = (fn, ...args) => callbacks.get(fn)(args);
  const exit = (fn, ...args) => callbacks.get(fn + '.exit')(args);
  const words = new Map();
  function value(address, v) {
    if (v !== undefined) words.set(address, v);
    return words.get(address) || 0;
  }
  const g = {
    on(fn, callback, { exit } = {}) { callbacks.set(fn + (exit ? '.exit' : ''), callback); },
    u32: value, u16: value, s16: value, u8: value, frameNo: 43,
  };
  return { g, enter, exit };
}

test('only a live allocation during a GCL command inherits its call path', () => {
  const { g, enter, exit } = hooks();
  const game = liveScripts(g, null);
  const task = 0x02004000;
  g.u16(task + 16, 17);
  enter('Script_Call', 6165);
  enter('Script_CallInlineProcedure', 0x08da00d8);
  enter('Script_Call', 914);
  enter('Script_ExecuteNativeCommand', 0x08e0888a);
  exit('Task_Create', task);
  exit('Script_ExecuteNativeCommand');
  exit('Script_Call');
  exit('Script_CallInlineProcedure');
  exit('Script_Call');
  const snapshot = game.snapshot();
  assert.deepEqual(game.origin(task, 17), {
    actorId: 17, chain: [6165, 914], sites: [0x08da00d8, 0x08e0888a], command: 0x08e0888a, frame: 43,
  });
  assert.equal(game.origin(task, 18), undefined);
  exit('Task_CreateFromHeapEnd', task);
  assert.equal(game.origin(task, 17), undefined);
  game.restore(snapshot);
  assert.equal(game.origin(task, 17).chain[0], 6165);
});

test('old script pointers still point to their original bytes after edit, restore and branch', () => {
  const { g } = hooks();
  const memory = { buffer: new ArrayBuffer(0x09000000) };
  const game = liveScripts(g, memory);
  const id = 6161;
  const slot = 0x08d5a860 + 4 * (id - 1);
  g.u32(slot, 0x111);
  const before = game.snapshot();
  function compile(c) {
    const address = game.list().free;
    return { id, address, size: 2, entry: address - 0x08dd6ba0, data: btoa(c + 'x'), source: c };
  }
  const a = compile('A');
  const stale = compile('B');
  const install = game.plan(a);
  assert.equal(g.u32(slot), 0x111);
  install();
  assert.equal(g.u32(slot), a.entry);
  assert.throws(() => game.plan(stale), /Stale/);
  const first = game.snapshot();
  const b = compile('B');
  game.plan(b)();
  assert.equal(game.active(id).source, 'B');
  assert.equal(g.u32(slot), b.entry);
  game.restore(first);
  assert.equal(game.active(id).source, 'A');
  assert.equal(g.u32(slot), a.entry);
  const c = compile('C');
  assert.ok(c.address > b.address);
  game.plan(c)();
  game.restore(before, true);
  assert.equal(g.u32(slot), c.entry);
  game.plan({ id, remove: true })();
  assert.equal(game.active(id), undefined);
  assert.equal(g.u32(slot), 0x111);
  game.restore(first);
  assert.equal(g.u32(slot), a.entry);
  game.restore(before);
  assert.equal(g.u32(slot), 0x111);
  for (const edit of [a,b,c]) assert.equal(new Uint8Array(memory.buffer)[edit.address], edit.source.charCodeAt(0));
});

test('reading a variable follows moved state and handles bit arrays', () => {
  const { g } = hooks();
  const game = liveScripts(g, null);
  const field = { pointer: 0x02000710, width: 1, offset: 4, bit: 14 };
  assert.deepEqual(game.read([field]), [null]);
  g.u32(field.pointer, 0x02008000);
  g.u8(0x02008005, 64);
  assert.deepEqual(game.read([field]), [1]);
  g.u32(field.pointer, 0x02008200);
  assert.deepEqual(game.read([field]), [0]);
  assert.throws(() => game.read([{ ...field, pointer: 0x02000000 }]));
});

test('recording input uses active-low keys and restoring a partial chunk cannot replace another take', () => {
  const { g, enter } = hooks();
  const control = new Int32Array(new SharedArrayBuffer(32));
  control[3] = 232;
  const log = createPollLog(g, control);
  const tick = () => enter('Input_UpdatePadStates');
  assert.throws(log.encode, /first input/);
  g.u16(0x04000130, 0xfffd);
  g.u32(0x02000710, 0x02007100);
  g.u32(0x02000580, 0x02006500);
  g.u16(0x02007128, 400);
  g.u16(0x02006924, 399);
  g.u16(0x02006928, 333);
  g.u32(0x03005308, 174);
  g.u32(0x020076a4, 6165);
  g.s16(0x02006530, -34);
  for (let i = 0; i < 258; i++) tick();
  const fork = log.snapshot();
  tick();
  const original = log.snapshot();
  const take = Buffer.from(log.encode(), 'base64');
  assert.equal(take.length, 259 * ROW_BYTES);
  assert.equal(take.readUInt16LE(), 2);
  assert.equal(take[2], 232);
  assert.equal(take.readUInt32LE(4), 6165);
  assert.equal(take.readUInt16LE(8), 400);
  assert.equal(take.readInt16LE(10), -34);
  assert.equal(take.readUInt16LE(16), 399);
  assert.equal(take.readUInt16LE(18), 333);
  assert.equal(take.readUInt32LE(35), 174);
  g.u16(0x04000130, 0xfffe);
  log.restore(fork);
  tick();
  const branch = Buffer.from(log.encode(), 'base64');
  assert.equal(branch.readUInt16LE(258 * ROW_BYTES), 1);
  log.restore(original);
  assert.deepEqual(Buffer.from(log.encode(), 'base64'), take);
  for (let i = 259; i < 10800; i++) tick();
  assert.equal(Buffer.from(log.encode(), 'base64').length, 10800 * ROW_BYTES);
  tick();
  assert.throws(log.encode, /minutes/);
  log.restore(fork);
  assert.equal(Buffer.from(log.encode(), 'base64').length, 258 * ROW_BYTES);
});

test('trace a player through its actual entrance, not a matching pair of numbers', () => {
  const { g, enter, exit } = hooks();
  const game = liveScripts(g, null);
  const task = 0x02008000;
  g.u16(task + 16, 41);
  g.u32(0x02000710, 0x02003000);
  g.u32(0x02000708, 0x02004000);
  g.u32(0x020035a4, 3243);
  g.s16(0x02003030, 1664);
  g.s16(0x02003032, 256);
  g.s16(0x02003034, 2944);
  g.s16(0x02004070, 7);
  enter('Script_Call', 3243);
  for (const [address, id] of [[148973415, 3244], [148973444, 909], [148748554, 928], [148749847, 904]]) {
    enter('Script_CallInlineProcedure', address);
    enter('Script_Call', id);
  }
  enter('Script_ExecuteNativeCommand', 148748062);
  exit('Task_Create', task);
  const origin = game.origin(task, 41);
  g.s16(0x02003034, 2694);
  assert.deepEqual(origin.spawn, { scene: 3243, entrance: 7, x: 1664, y: 256, z: 2944 });
  const actor = { player: true, position: { x: 1664, y: 256, z: 2694 }, origin };
  assert.deepEqual(traceEntrance(actor), { id: 3244, address: 148973444, helper: 909, specialized: false });
  assert.equal(traceEntrance({ ...actor, player: false }), undefined);
  assert.deepEqual(changedLines('a\nb\nc\nc', 'a\nb\nd\ne\nc'),
    { firstLine: 3, before: ['c'], after: ['d', 'e'] });
});
test('a call that reaches the registry still needs to pass the saved defeat check', () => {
  const { g, enter, exit } = hooks();
  const game = liveScripts(g, null);
  const call = 0x08e26810, native = 0x08df0020, record = 0x02002020;
  g.u8(call, 0x6d); // two-byte packet header
  g.u8(native, 0x72);
  g.u16(record, 4006);
  g.u16(record + 2, 0x331e);
  g.u16(record + 4, 2);
  const p = { x: 2176, y: 256, z: 1664 };
  g.at = () => ({ body: { id: 0x331e, position: p }, health: 290, experience: 124, hudLabel: 19 });
  const start = game.snapshot();
  enter('Script_Call', 4005);
  enter('Script_CallInlineProcedure', call + 2);
  enter('Script_ExecuteNativeCommand', native + 1);
  enter('SceneActorRegistry_LinkActor', 0x02004300);
  exit('SceneActorRecord_FindPair', record);
  exit('SceneActorRecord_CanRecordPair', 0);
  exit('SceneActorRegistry_LinkActor', 0);
  exit('Script_ExecuteNativeCommand');
  exit('Script_CallInlineProcedure');
  exit('Script_Call');
  const blocked = game.snapshot();
  const failed = game.visit(call);
  assert.equal(failed.caller, 4005);
  assert.deepEqual(failed.effects, game.visit(native).effects);
  assert.equal(failed.effects[0].blocked, 'recorded');
  assert.equal(failed.effects[0].linked, false);
  assert.deepEqual(failed.effects[0].record, { scene: 4006, name: 0x331e, ticks: 2 });
  enter('Script_CallInlineProcedure', call + 2);
  enter('SceneActorRegistry_LinkActor', 0x02004300);
  exit('SceneActorRecord_FindPair', 0);
  exit('SceneActorRecord_CanRecordPair', 1);
  exit('SceneActorRegistry_LinkActor', 1);
  exit('Script_CallInlineProcedure');
  assert.equal(game.visit(call).effects[0].linked, true);
  game.restore(start);
  assert.equal(game.visit(call).frame, undefined);
  game.restore(blocked);
  assert.deepEqual(game.visit(call), failed);
});

test('a trigger created during an inline call keeps its resolved position after the trigger moves', () => {
  const { g, enter, exit } = hooks();
  const game = liveScripts(g, null);
  const call = 0x08df1000;
  g.u8(call, 0x65);
  const trigger = { type: 1, id: 0, kind: 13, started: 0, position: { x: 640, y: 256, z: 2176 }, flip: 1 };
  g.at = () => trigger;
  enter('Script_CallInlineProcedure', call + 1);
  enter('TriggerManager_InsertTrigger', 0x02000100);
  exit('Script_CallInlineProcedure');
  trigger.position.z = 17;
  enter('TriggerManager_InsertTrigger', 0x02000100);
  assert.deepEqual(game.visit(call).effects, [{ kind: 'container', id: 0, variant: 13,
    hidden: false, position: { x: 640, y: 256, z: 2176 }, flip: 1, frame: 43 }]);
  assert.equal(game.visit(0x2000000), null);
});
test('a bad second procedure leaves both directory entries and the allocator unchanged', () => {
  const { g } = hooks();
  const game = liveScripts(g, { buffer: new ArrayBuffer(0x09000000) });
  const address = game.list().free;
  const slot = id => 0x08d5a860 + 4 * (id - 1);
  const block = (id, at) => ({ id, address: at, size: 3, source: 'abc',
    entry: at - 0x08dd6ba0, data: btoa('abc') });
  const a = block(12, address), b = block(14, address + 4);
  g.u32(slot(12), 11);
  g.u32(slot(14), 22);
  const original = game.snapshot();
  assert.throws(() => game.planMany([a, block(14, address)]), /Stale/);
  assert.throws(() => game.planMany([a, { ...b, id: 12 }]), /One edit/);
  assert.equal(game.list().free, address);
  assert.equal(g.u32(slot(12)), 11);
  const apply = game.planMany([a, b]);
  assert.equal(g.u32(slot(14)), 22);
  apply();
  assert.equal(game.list().free, address + 8);
  assert.equal(g.u32(slot(12)), a.entry);
  assert.equal(g.u32(slot(14)), b.entry);
  const changed = game.snapshot();
  game.planMany([{ id: 14, remove: true }, block(12, address + 8)])();
  assert.equal(g.u32(slot(14)), 22);
  game.restore(changed);
  assert.equal(g.u32(slot(14)), b.entry);
  game.restore(original);
  assert.equal(g.u32(slot(12)), 11);
  assert.equal(g.u32(slot(14)), 22);
});

test('text rewinds both the directory and its read history without overwriting a past edit', () => {
  const { g, enter, exit } = hooks();
  const memory = { buffer: new ArrayBuffer(0x09000000) };
  const scripts = liveScripts(g, memory);
  const text = liveText(g, scripts, { texts: [{ id: 9977 }] });
  const base = 0x08e88000;
  const word = base + 9977 * 4;
  g.u32(0x0200044c, base);
  g.u32(word, 0x80001234);
  g.u32(word + 4, 0x80005555);
  enter('Script_Call', 2160);
  enter('Text_LookupString', 9977);
  exit('Script_Call');
  assert.equal(text.read(9977).caller, 2160);
  g.frameNo++;
  enter('Text_LookupString', 9977);
  enter('Text_LookupString', 9978);
  enter('Text_LookupString', 0);
  assert.equal(text.reads().length, 1);
  assert.equal(text.read(9977).first, 43);
  const original = text.snapshot();
  const data = { id: 9977, text: 'One', data: btoa('One\0') };
  const apply = text.plan(data);
  assert.equal(g.u32(word), 0x80001234);
  const at = apply();
  const v1 = text.snapshot(), pointer = g.u32(word);
  assert.notEqual(pointer, 0x80001234);
  assert.throws(apply, /layout/);
  g.frameNo += 12;
  enter('Text_LookupString', 9977);
  assert.equal(text.read(9977).first, g.frameNo);
  assert.equal(text.read(9977).address, at);
  const next = text.plan({ ...data, data: btoa('Two\0'), text: 'Two' })();
  assert.equal(next, at + 4);
  const later = g.u32(word);
  text.restore(original, true);
  assert.equal(g.u32(word), later);
  assert.equal(text.changes()[0].text, 'Two');
  text.restore(original, false);
  assert.equal(g.u32(word), 0x80001234);
  assert.deepEqual(text.changes(), []);
  assert.equal(text.read(9977).frame, 44);
  text.restore(v1, false);
  assert.equal(g.u32(word), pointer);
  assert.equal(text.changes()[0].text, 'One');
  assert.deepEqual([...new Uint8Array(memory.buffer, at, 4)], [79, 110, 101, 0]);
  assert.throws(() => text.plan({ ...data, id: 0 }), /loaded/);
  assert.throws(() => text.plan({ ...data, id: 9978 }), /loaded/);
  assert.throws(() => text.plan({ ...data, data: btoa('ab\0c') }), /Invalid/);
});

test('replaying a text lookup can start part way through a button hold', () => {
  const take = createTake();
  for (let i = 0; i < 11; i++) take.append(1, 10);
  take.append(1, 25);
  take.append(0, 25);
  assert.deepEqual(take.tail(4), [
    { buttons: 1, solar: 10, frames: 2 },
    { buttons: 1, solar: 25, frames: 1 },
    { buttons: 0, solar: 25, frames: 1 },
  ]);
  assert.throws(() => take.tail(14), /No complete/);
  take.invalidate('different controls');
  assert.throws(() => take.tail(1), /No complete/);
});
test('cue seeks trim the last hold or wait at the last light level', () => {
  const t = createTake();
  for (let i = 0; i < 8; i++) t.append(1, 120);
  for (let i = 0; i < 7; i++) t.append(8, 90);
  const original = t.tail(12);
  assert.deepEqual(t.until(12, 6), [original[0], { frames: 1, buttons: 8, solar: 90 }]);
  assert.deepEqual(t.until(12, 12), original);
  assert.deepEqual(t.until(12, 22), [...original, { frames: 10, buttons: 0, solar: 90 }]);
  assert.deepEqual(t.tail(12), original);
});
