// Live code swap: run a rebuilt game module (port/hot_build.py) on the memory of
// the running one, so play continues from the same frame with the new C.
//
// The game's state is all in linear memory: GBA RAM and I/O at their own
// addresses, the port runtime's variables in the module's data and BSS, the
// shadow stack. The wasm call stack is not: it belongs to the instance that
// built it. So the old instance runs the rest of the current frame, and when
// TaskSystem_RunFrame returns to AgbMain's endless loop (nothing of the game
// is on the wasm stack there) the hook import throws to unwind it. The new
// instance, built with --import-memory, then re-enters that loop through
// port_game_continue (port/game/game.c) with the same shadow stack pointer.
//
// Instantiating writes the new module's data segments and zeroes its BSS
// (wasm-ld's start function for imported memory), so the live bytes of that
// range are saved and written back. port/core/wasm_layout.py has already
// checked that data, BSS, globals and the function-pointer table are laid out
// identically; the export checks below confirm it.
//
// The frame continues: the director (director.mjs) bookmarks the frame
// before the swap and restores it on the first frame of the new code, so the
// new code starts from the exact frame the player saw.
const STACK_TOP = 4194304; // -z stack-size, --stack-first in port/build_game.py
const KEEP = 8; // compiled modules kept for undo and rewind (each about 6 MB of code)

class HotSwap extends Error {}

export function createHotSwap({ ex, g, imports }) {
  const modules = new Map(), urls = new Map();
  const runFrame = g.addr('TaskSystem_RunFrame') & ~1;
  let version = 'base', pending = null;

  function load(target) {
    const t0 = performance.now();
    const cached = modules.get(target);
    if (cached) return { ...cached, fetchMs: 0, compileMs: 0, cached: true };
    const url = urls.get(target);
    if (!url) throw new Error(`No build of code version ${target} in this tab. Apply the C edit again.`);
    // The worker never returns to its event loop while the game runs, so this
    // fetch and compile are synchronous (both are allowed in a worker).
    const xhr = new XMLHttpRequest();
    xhr.open('GET', url, false);
    xhr.responseType = 'arraybuffer';
    xhr.send();
    if (xhr.status !== 200) throw new Error(`Could not fetch the rebuilt game (${xhr.status})`);
    const t1 = performance.now();
    const module = new WebAssembly.Module(xhr.response);
    const entry = { module, bytes: xhr.response.byteLength };
    modules.set(target, entry);
    for (const key of modules.keys()) {
      if (modules.size <= KEEP) break;
      if (key !== version && key !== target) modules.delete(key);
    }
    return { ...entry, fetchMs: t1 - t0, compileMs: performance.now() - t1, cached: false };
  }

  function instantiate(module) {
    const memory = ex.memory, end = ex.__heap_base.value;
    const live = new Uint8Array(memory.buffer, STACK_TOP, end - STACK_TOP).slice();
    try {
      return new WebAssembly.Instance(module, { env: { ...imports.env, memory } });
    } finally {
      new Uint8Array(memory.buffer, STACK_TOP, end - STACK_TOP).set(live);
    }
  }

  // Prepare everything that can fail while the old code still runs. The
  // game then plays the rest of this frame and swaps when the frame ends.
  function begin(target, done) {
    if (pending) throw new Error('A code swap is already running');
    const t0 = performance.now();
    const loaded = load(target);
    const t1 = performance.now();
    const instance = instantiate(loaded.module);
    const next = instance.exports;
    for (const name of ['__heap_base', '__stack_pointer']) {
      if (!next[name]) throw new Error('The rebuilt game lacks ' + name);
    }
    if (next.__heap_base.value !== ex.__heap_base.value || next.port_hook_state() !== ex.port_hook_state() ||
        typeof next.port_game_continue !== 'function')
      throw new Error('The rebuilt game lays out its memory differently. Reload the page to run it.');
    const hookId = g.on('TaskSystem_RunFrame', () => {}, { exit: true });
    pending = { target, done, next, hookId, frame: g.frameNo,
      timings: { fetch: loaded.fetchMs, compile: loaded.compileMs, instantiate: performance.now() - t1,
                 bytes: loaded.bytes, cachedModule: loaded.cached }, started: t0 };
  }

  function hook(kind, address) {
    if (pending && !pending.stack && kind === 2 && address === runFrame) {
      pending.stack = ex.__stack_pointer.value;
      pending.frameEnd = performance.now();
      throw new HotSwap('code swap at the end of a frame');
    }
  }

  // runGame's catch: hand over to the new instance.
  function swap(error) {
    if (!(error instanceof HotSwap) || !pending?.stack) return null;
    const p = pending;
    for (const key of Object.keys(ex)) delete ex[key];
    Object.assign(ex, p.next);
    ex.__stack_pointer.value = p.stack;
    version = p.target;
    g.off(p.hookId);
    p.swapped = performance.now();
    return () => ex.port_game_continue();
  }

  // Called first thing in each frame import. The frame after a swap belongs
  // to the director, which restores the frame the swap started from.
  function frame() {
    if (!pending) return false;
    const p = pending;
    pending = null;
    if (!p.swapped) {
      g.off(p.hookId);
      p.done({ error: 'The game did not return to its main loop within a frame (it was inside a nested wait). ' +
               'Step a frame and apply again.' });
      return true;
    }
    const t = p.timings;
    p.done({ timings: { fetchMs: round(t.fetch), compileMs: round(t.compile), instantiateMs: round(t.instantiate),
      restOfFrameMs: round(p.frameEnd - p.started - t.fetch - t.compile - t.instantiate),
      handOverMs: round(performance.now() - p.frameEnd), totalMs: round(performance.now() - p.started),
      moduleBytes: t.bytes, cachedModule: t.cachedModule, stack: p.stack } });
    return true;
  }

  return {
    begin, hook, swap, frame,
    register(target, url) { if (target && url) urls.set(target, url); },
    get version() { return version; },
    get running() { return !!pending; },
  };
}

function round(ms) { return Math.round(ms * 10) / 10; }
