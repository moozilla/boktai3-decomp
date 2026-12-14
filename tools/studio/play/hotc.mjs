// C hot reload: edit a game C function and run it in this game without a
// reload. The Studio server rebuilds the edited unit (tools/studio/play/hotc.py,
// port/hot_build.py) and checks it against the ROM; the worker swaps the new
// module in at the end of the current frame and restores that frame
// (port/web/hot-swap.mjs), so play continues from the same instant.
// Edits never touch src/ unless the export asks to keep them.
const $ = id => document.getElementById(id);
const actions = new Set(['c_source', 'apply_c', 'revert_c', 'export_c']);

async function api(action, payload) {
  const response = await fetch('/api/play/c/' + action, {
    method: 'POST', body: JSON.stringify(payload), headers: { 'Content-Type': 'application/json' },
  });
  if (!response.ok && !response.headers.get('content-type')?.includes('application/json'))
    throw new Error('Could not reach the C builder');
  const data = await response.json();
  if (data.error) throw new Error(data.error);
  return data;
}

export function createCPanel({ session, execute, toast, pane }) {
  const earlier = []; // code versions before each apply in this tab, for a plain undo
  let current = null, busy = false;
  const ms = t => Math.round(t);
  const status = (text, bad = false) => {
    $('c-status').textContent = text;
    $('c-status').classList.toggle('bad', bad);
  };
  const run = f => async (...args) => {
    try { await f(...args); } catch (e) { status(e.message, true); }
  };

  async function codeVersion() {
    return (await session.command({ action: 'pause' })).code || 'base';
  }
  async function swap(target, name) {
    return session.command({ action: 'hot', version: target, url: `/play/hot/${target}.wasm`,
      baseUrl: '/play/hot/base.wasm', name });
  }

  async function apply(cmd) {
    const t0 = performance.now();
    const version = await codeVersion();
    let built = null, target;
    if (cmd.action === 'apply_c') {
      built = await api('build', { version, name: cmd.name, file: cmd.file, source: cmd.source,
        find: cmd.find, replace: cmd.replace });
      target = built.version;
    } else if (cmd.name || cmd.file) {
      built = await api('build', { version, revert: true, name: cmd.name, file: cmd.file });
      target = built.version;
    } else {
      target = earlier.at(-1);
      if (!target) throw new Error('No C edit to undo in this tab');
    }
    const t1 = performance.now();
    const what = cmd.name || cmd.file || 'C';
    if (cmd.preview) return { preview: true, ...built, timings: { buildMs: ms(t1 - t0) } };
    const swapped = await swap(target, (cmd.action === 'apply_c' ? 'Before C edit: ' : 'Before undoing ') + what);
    const t2 = performance.now();
    if (cmd.action === 'apply_c') earlier.push(version);
    else if (!(cmd.name || cmd.file)) earlier.pop();
    const result = {
      code: target, previousCode: version, undo: swapped.undo, frame: swapped.frame, scene: swapped.scene,
      file: built?.file, function: built?.function, editedFiles: built?.editedFiles,
      matchesRom: built?.matchesRom, matches: built?.matches,
      timings: { editToRunningMs: ms(t2 - t0), buildRequestMs: ms(t1 - t0), swapRequestMs: ms(t2 - t1),
        server: built && { ...built.build, check: Math.max(0, ...built.matches.map(m => m.seconds)),
          total: built.serverSeconds, cached: built.cached }, swap: swapped.swap },
      note: 'Running from the same frame with the new code. Undo with revert_c, or restore the undo frame to go back in time with the old code.',
    };
    return result;
  }

  async function command(cmd) {
    if (busy) throw new Error('A C edit is already being applied');
    busy = true;
    try {
      if (cmd.action === 'c_source') return await api('source', { version: await codeVersion(), name: cmd.name, file: cmd.file });
      if (cmd.action === 'export_c') return await api('export', { version: await codeVersion(), keep: !!cmd.keep });
      return await apply(cmd);
    } finally {
      busy = false;
    }
  }

  // ---- the C tab ----------------------------------------------------------
  async function open(name) {
    const found = await execute({ action: 'c_source', name });
    current = found;
    $('c-function').textContent = found.function + (found.edited ? ' (edited)' : '');
    $('c-file').textContent = found.file + ':' + found.line;
    $('c-source').value = found.source;
    $('c-fields').hidden = false;
    status(found.editedFiles.length ? 'C edits in this game: ' + found.editedFiles.join(', ') : 'The original C.');
  }
  function report(result) {
    const t = result.timings;
    const match = result.matchesRom === undefined ? '' :
      result.matchesRom ? ' Still matches the ROM.' : ' No longer matches the ROM (a mod, not decomp work).';
    status(`Running the new code from frame ${result.frame ?? ''} in ${(t.editToRunningMs / 1000).toFixed(1)} s ` +
      `(build ${(t.buildRequestMs / 1000).toFixed(1)} s, swap ${(t.swapRequestMs / 1000).toFixed(1)} s).` + match);
  }
  $('view-c').onclick = () => pane('c');
  $('c-open').onsubmit = e => {
    e.preventDefault();
    run(() => open($('c-name').value.trim()))();
  };
  $('c-apply').onclick = run(async () => {
    if (!current) throw new Error('Open a function first');
    status('Building and swapping…');
    const result = await execute({ action: 'apply_c', name: current.function, source: $('c-source').value });
    report(result);
    toast('C edit running');
    current.edited = true;
  });
  $('c-undo').onclick = run(async () => {
    status('Swapping the previous code back…');
    const result = await execute({ action: 'revert_c' });
    report(result);
    if (current) await open(current.function);
  });
  $('c-export').onclick = run(async () => {
    const result = await execute({ action: 'export_c' });
    status('Wrote ' + result.patch + ' (' + result.files.join(', ') + '). src/ is unchanged.');
  });
  return { handles: cmd => actions.has(cmd.action), command, open, get dirty() { return earlier.length > 0; } };
}
