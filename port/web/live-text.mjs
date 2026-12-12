// Game text is addressed by ID. The directory mixes string and binary
// entries. A live edit changes a single string pointer. The old bytes stay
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
  g.on('Text_LookupString', ([id]) => {
    const at = slot(id);
    if (!at) return;
    const word = g.u32(at);
    if (!(word >>> 31)) return;
    const old = recent.get(id);
    const now = g.frameNo;
    // Keep the beginning of a run of repeated reads (e.g. scrolling labels).
    const first = old && now - old.frame <= 2 ? old.first : now;
    recent.delete(id);
    recent.set(id, { id, first, frame: now, address: DATA + (word & 0x7fffffff),
      caller: scripts.context()?.chain.at(-1) });
    if (recent.size > 96) recent.delete(recent.keys().next().value);
  });

  function plan(item) {
    const { id, text, data } = item;
    const at = slot(id);
    if (!at || !(g.u32(at) >>> 31)) throw new Error('Choose a loaded text entry');
    if (typeof text !== 'string' || !text || typeof data !== 'string')
      throw new Error('Expected a compiled line');
    const bytes = Uint8Array.from(atob(data), ch => ch.charCodeAt(0));
    if (bytes.length < 2 || bytes.length > 8193 || bytes.indexOf(0) !== bytes.length - 1)
      throw new Error('Invalid encoded text');
    const write = scripts.planData(bytes, project?.english ? 0x08ef0000 : 0x09000000);
    return () => {
      if (slot(id) !== at) throw new Error('The game reloaded the directory. Edit on the next lookup.');
      const address = write();
      const word = (0x80000000 | (address - DATA)) >>> 0;
      if (!initial.has(at)) initial.set(at, g.u32(at));
      g.u32(at, word);
      installed = new Map(installed);
      installed.set(at, { id, text, word });
      return address;
    };
  }
  function restore(saved, keep) {
    recent = new Map(saved.recent);
    if (!keep) installed = saved.installed;
    for (const [addr, word] of initial) g.u32(addr, installed.get(addr)?.word ?? word);
  }
  return {
    plan, restore,
    snapshot: () => ({ recent: new Map(recent), installed }),
    changes: () => [...installed.values()].map(({ id, text }) => ({ id, text })),
    reads: () => [...recent.values()].reverse(),
    read: id => recent.get(id),
  };
}
