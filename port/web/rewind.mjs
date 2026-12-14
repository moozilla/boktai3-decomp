// A VBlank is the one place where the host can return to the same game call.
// The live Wasm stack isn't serializable. Only the active part of the shadow
// stack, the module's globals and static data, and the GBA RAM banks are in
// linear memory. Refuse to transplant them to a different stack depth.
const STACK_TOP = 4194304; // -z stack-size, --stack-first in port/build_game.py
const BANKS = [[0x02000000, 0x40000], [0x03000000, 0x8000], [0x04000000, 0x400],
  [0x05000000, 0x400], [0x06000000, 0x18000], [0x07000000, 0x400]];

export function frameRanges(ex) {
  const sp = ex.__stack_pointer.value;
  const end = ex.__heap_base.value;
  if (sp < 0 || sp > STACK_TOP || end < STACK_TOP || end > BANKS[0][0] || (sp | end) & 3)
    throw new Error('Unexpected game memory layout');
  return [[sp, STACK_TOP - sp], [STACK_TOP, end - STACK_TOP], ...BANKS];
}

export function checkStack(ex, sp) {
  const now = ex.__stack_pointer.value;
  if (now !== sp) throw new Error(`Cannot restore at a different stack depth (sp ${now} vs ${sp}). Advance a frame and try again.`);
}

// A full copy of the module on every tick would exhaust a browser tab in
// seconds. Consecutive records share immutable pages. A record owns all of
// its references, so a bookmark survives eviction of any earlier frames.
const WORDS = 1024;
function unchanged(words, offset, n, page) {
  if (!page || page.data.length !== n) return false;
  for (let i = 0; i < n; i++) if (words[offset + i] !== page.data[i]) return false;
  return true;
}

export function createRewind(ex, { bytes = 80 * 1024 * 1024, limit = 160, marks = 12, undos = 6 } = {}) {
  const timeline = [];
  let entrance = null;
  const bookmarks = new Map();
  let next = 1, used = 0, head = null;

  function capture(meta) {
    const ranges = frameRanges(ex);
    const record = { id: next++, meta, sp: ranges[0][0], ranges, pages: [] };
    const words = new Uint32Array(ex.memory.buffer);
    const previous = head?.sp === record.sp ? head.pages : [];
    for (const [base, length] of ranges) {
      const end = (base + length) >>> 2;
      for (let p = base >>> 2; p < end; p += WORDS) {
        const n = Math.min(WORDS, end - p);
        let page = previous[record.pages.length];
        if (!unchanged(words, p, n, page)) {
          page = { data: words.slice(p, p + n), refs: 0 };
          used += page.data.byteLength;
        }
        page.refs++;
        record.pages.push(page);
      }
    }
    return record;
  }

  // An undo of a script edit should also undo its loss of rewind history.
  // Keep just the frame before that call, sharing its immutable pages.
  function retain(sample) {
    for (const page of sample.pages) page.refs++;
    return { id: sample.id, meta: sample.meta, sp: sample.sp, ranges: sample.ranges, pages: sample.pages };
  }
  function release(record) {
    if (record.before) release(record.before);
    if (record === head) head = null;
    for (const page of record.pages) if (!--page.refs) used -= page.data.byteLength;
  }
  function trim() {
    while (timeline.length && (timeline.length > limit || used > bytes)) release(timeline.shift());
  }
  function remember(meta) {
    const record = capture(meta);
    head = record;
    timeline.push(record);
    trim();
  }
  function mark(meta, name, automatic = false, before) {
    const previous = [...bookmarks.values()].filter(r => r.automatic === automatic);
    if (!automatic && previous.length >= marks) throw new Error('Delete a bookmark to make room for another one');
    const anchor = before == null ? null : timeline.find(r => r.id === before);
    if (before != null && !anchor) throw new Error('That call has left the rewind history');
    const record = capture(meta);
    if (anchor) record.before = retain(anchor);
    record.name = name;
    record.automatic = automatic;
    // Drop only unpinned rewind samples under pressure. Named frames stay.
    trim();
    if (used > bytes) {
      release(record);
      throw new Error('Rewind memory full. Delete an older bookmark first.');
    }
    head = record;
    bookmarks.set(record.id, record);
    if (automatic && previous.length >= undos) forget(previous[0].id);
    return publicInfo(record);
  }
  function forget(id) {
    const record = bookmarks.get(id);
    if (!record) throw new Error('Unknown bookmark');
    release(record);
    bookmarks.delete(id);
  }
  // A private return point after Continue, before the room script runs.
  // It shares the same page budget and cannot be erased by a UI action.
  function keepEntrance(meta) {
    if (entrance) throw new Error('Already saved the entrance');
    const record = capture(meta);
    if (used > bytes) { release(record); return; }
    entrance = head = record;
  }
  function restore(id, replay = false) {
    const record = bookmarks.get(id) || timeline.find(r => r.id === id);
    if (record) return load(record);
    // A large new bookmark may have evicted its own replay point.
    const saved = replay && [...bookmarks.values()].find(r => r.before && r.before.id === id);
    if (!saved) throw new Error('That frame has expired');
    while (timeline.length) release(timeline.pop());
    timeline.push(retain(saved.before));
    return load(timeline[0]);
  }
  function canReplay() {
    return !!entrance && entrance.sp === ex.__stack_pointer.value;
  }
  function load(record) {
    if (!record) throw new Error('That frame has expired');
    checkStack(ex, record.sp);
    const words = new Uint32Array(ex.memory.buffer);
    let i = 0;
    for (const [base, length] of record.ranges) {
      const end = (base + length) >>> 2;
      for (let p = base >>> 2; p < end; p += WORDS) words.set(record.pages[i++].data, p);
    }
    // A bookmark may belong to another playthrough. Preserve named
    // alternatives, never splice two unrelated histories together.
    if (record.name !== undefined || record === entrance) while (timeline.length) release(timeline.pop());
    else while (timeline.at(-1) !== record) release(timeline.pop());
    if (record.before) timeline.push(retain(record.before));
    head = record;
    return record.meta;
  }
  function publicInfo(r) {
    return { id: r.id, name: r.name, automatic: r.automatic, frame: r.meta.frame, scene: r.meta.scene, life: r.meta.life, code: r.meta.code };
  }
  function list() {
    return { bytes: used, budget: bytes, past: timeline.map(publicInfo), marks: [...bookmarks.values()].map(publicInfo) };
  }
  return { remember, mark, forget, restore, list, keepEntrance, canReplay, returnToEntrance: () => load(entrance) };
}
// A fresh movie may run ahead under the video to prepare short, live
// handoffs. Its private frames must never displace a user bookmark. If
// these pages fill up we keep the earlier stops and replay a longer tail.
export function createMovieFrames(ex, at, first, { bytes = 32 * 1024 * 1024, interval = 240 } = {}) {
  const ring = createRewind(ex, { bytes, marks: 48 });
  const keys = [{ id: ring.mark(first, 'Start').id, at }];
  let full = false;
  return {
    sample(pos, snapshot) {
      if (full || keys.length === 48 || pos - keys.at(-1).at < interval) return;
      try {
        keys.push({ id: ring.mark(snapshot(), 'Film').id, at: pos });
      } catch (error) {
        if (!/Rewind memory full/.test(error.message)) throw error;
        full = true;
      }
    },
    get bytes() { return ring.list().bytes; },
    get count() { return keys.length; },
    nearest(pos) {
      const key = keys.findLast(k => k.at <= pos);
      if (!key) throw new Error('Choose a picture after the start of the game');
      return key;
    },
    start: keys[0],
    restore: ring.restore,
  };
}
