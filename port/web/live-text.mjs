// Game text is addressed by ID. The directory mixes string and binary
// entries. A live edit changes a single pointer. The old bytes stay
// readable by any text window still holding its previous source.
const BASE = 0x08000000;
const DATA = 0x08d74ddc;
const OFFSETS = 0x0200044c;
const ORIGINAL = 9977;

export function liveText(g, scripts, project) {
  const count = ORIGINAL + (project?.texts || []).filter(t => t.id >= ORIGINAL).length;
  const slot = id => {
    if (!Number.isInteger(id) || id < 0 || id >= count) return 0;
    const table = g.u32(OFFSETS);
    return table >= BASE && table + 4 * count <= 0x09000000 ? table + 4 * id : 0;
  };
  let recent = new Map(), installed = new Map();
  const initial = new Map();
  // Ordered pickups pass a binary text ID to 1131. Its child 1132
  // reads three consecutive halfwords. Only attribute a row when all
  // three reads and the directory lookup have the same caller.
  let pending, pickups = [];
  g.on('ScriptUtility_ReadIndexed', ([value]) => {
    if (!pending || pending.frame !== g.frameNo || !Number.isInteger(value)) return;
    const chain = scripts.context()?.chain;
    if (chain?.at(-1) !== 1132 || chain.at(-2) !== 1131 ||
        pending.chain.length + 2 !== chain.length ||
        !pending.chain.every((id, i) => chain[i] === id) || scripts.active(1132)) return;
    pending.words.push(value);
    if (pending.words.length !== 3) return;
    const { table, frame, words: [category, item, flag] } = pending;
    pickups = [{ frame, table, category, item, flag, caller: chain.at(-3), chain }, ...pickups.slice(0, 11)];
    pending.words = [];
  }, { exit: true });
  g.on('Text_LookupString', ([id]) => {
    const at = slot(id);
    if (!at) return;
    const word = g.u32(at);
    if (!(word >>> 31)) {
      const chain = scripts.context()?.chain;
      pending = chain?.length ? { table: id, chain, frame: g.frameNo, words: [] } : null;
      return;
    }
    const old = recent.get(id);
    const now = g.frameNo;
    // Keep the beginning of a run of repeated reads (e.g. scrolling labels).
    const first = old && now - old.frame <= 2 ? old.first : now;
    recent.delete(id);
    recent.set(id, { id, first, frame: now, address: DATA + (word & 0x7fffffff),
      caller: scripts.context()?.chain.at(-1) });
    if (recent.size > 96) recent.delete(recent.keys().next().value);
  });

  // This server-compiled table replaces one binary directory slot. It
  // shares the same arena and undo record as text, including on rewinds.
  function planRewards({ id, rows, data }) {
    const at = slot(id);
    if (!at || (g.u32(at) >>> 31) || !Array.isArray(rows) || !rows.length ||
        rows.some(r => r.id !== id) || typeof data !== 'string')
      throw new Error('Choose a loaded pickup table');
    const bytes = Uint8Array.from(atob(data), c => c.charCodeAt(0));
    if (!bytes.length || bytes.length > 176) throw new Error('Invalid pickup list');
    return redirect(id, at, bytes, { rows });
  }
  function plan(item) {
    const { id, text, data } = item;
    const at = slot(id);
    if (!at || !(g.u32(at) >>> 31)) throw new Error('Choose a loaded text entry');
    if (typeof text !== 'string' || !text || typeof data !== 'string')
      throw new Error('Expected a compiled line');
    const bytes = Uint8Array.from(atob(data), ch => ch.charCodeAt(0));
    if (bytes.length < 2 || bytes.length > 8193 || bytes.indexOf(0) !== bytes.length - 1)
      throw new Error('Invalid encoded text');
    return redirect(id, at, bytes, { text });
  }
  function redirect(id, at, bytes, entry) {
    const write = scripts.planData(bytes, project?.english ? 0x08ef0000 : 0x09000000);
    return () => {
      if (slot(id) !== at) throw new Error('The game reloaded the directory. Edit on the next lookup.');
      const address = write();
      const word = ((g.u32(at) & 0x80000000) | (address - DATA)) >>> 0;
      if (!initial.has(at)) initial.set(at, g.u32(at));
      g.u32(at, word);
      installed = new Map(installed);
      installed.set(at, { id, ...entry, word });
      return address;
    };
  }
  function restore(saved, keep) {
    pending = null;
    pickups = saved.pickups;
    recent = new Map(saved.recent);
    if (!keep) installed = saved.installed;
    for (const [addr, word] of initial) g.u32(addr, installed.get(addr)?.word ?? word);
  }
  return {
    plan, planRewards, restore,
    pickups: () => pickups,
    snapshot: () => ({ pickups, recent: new Map(recent), installed }),
    rewards: () => [...installed.values()].flatMap(row => row.rows || []),
    changes: () => [...installed.values()].filter(row => row.text != null).map(({ id, text }) => ({ id, text })),
    reads: () => [...recent.values()].reverse(),
    read: id => recent.get(id),
  };
}
