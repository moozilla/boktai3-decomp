// Use a trial to get from source to a live example, or start at the current
// frame. Reproduce a particular child with the same input and call path.
const $ = id => document.getElementById(id);
const hex = n => (n >>> 0).toString(16).padStart(8, '0').toUpperCase();
function element(tag, text, cls) {
  const e = document.createElement(tag);
  if (text != null) e.textContent = text;
  if (cls) e.className = cls;
  return e;
}
function source(address, name) {
  const a = element('a', name);
  a.href = '/code#' + hex(address);
  a.onclick = event => { event.preventDefault(); peek(a.href); };
  return a;
}
function section(text) { return element('h3', text); }
function muted(text) { return element('p', text, 'muted'); }
function printValue(field, after) {
  const value = after ? field.after : field.before;
  return (after ? field.to : field.from) || (field.type.endsWith('*') ? '0x' + hex(value) : String(value));
}

export function createTrace({ session, execute, api, run, pane, trials, chosen, label }) {
  const body = $('trace-body'), note = $('trace-note'), query = $('trace-query'), options = $('trace-options');
  let request = 0, target, timer;
  function button(text, fn, cls = 'link') {
    const b = element('button', text, cls);
    b.type = 'button';
    b.onclick = run(async () => {
      b.disabled = true;
      try { await fn(); } finally { b.disabled = false; }
    });
    return b;
  }
  function reset(keepDrafts) {
    request++;
    clearTimeout(timer);
    if (keepDrafts) return;
    query.value = '';
    target = null;
    $('trace-setup').hidden = true;
    body.replaceChildren();
    options.replaceChildren();
    note.textContent = '';
  }
  function setup(name, addr) {
    $('trace-target').textContent = name;
    const open = $('trace-code');
    open.hidden = !addr;
    if (addr) {
      open.href = '/code#' + hex(addr);
      open.onclick = e => { e.preventDefault(); peek(open.href); };
    }
    $('trace-setup').hidden = false;
    $('trace-here').textContent = target?.field ? 'Follow' : 'Watch here';
  }
  async function playExample(r, name, inside) {
    if (!await trials.confirmExit(false, false)) return;
    note.textContent = 'Replaying the call in a separate game…';
    return execute({ action: 'example', name, key: r.key, phase: r.phase, inside, discard: true });
  }
  async function find(search, first = 0) {
    const id = ++request;
    clearTimeout(timer);
    note.textContent = 'Reading local examples…';
    const r = await api('examples', { search, first });
    if (request !== id) return;
    body.replaceChildren();
    options.replaceChildren();
    body.scrollTop = 0;
    target = null;
    $('trace-setup').hidden = true;
    if (!search.trim()) {
      note.textContent = 'Select an actor or type a function name. You can also follow a field from Actors.';
      return;
    }
    if (!r.name) { note.textContent = 'No function by that name in the current port.'; return; }
    if (r.matches > 1 && search.trim().toLowerCase() !== r.name.toLowerCase()) {
      for (const option of r.options.slice(0, 9)) {
        const b = button(option.name, () => open(option.name));
        b.append(element('small', option.observed ? 'Recorded' : ''));
        options.append(b);
      }
      if (r.matches > 9) options.append(muted((r.matches - 9) + ' more matches. Keep typing to narrow the list.'));
    }
    target = { name: r.name };
    setup(r.name, r.address);
    note.textContent = 'Watch from here to the first return, or choose a recorded example below.';
    if (r.examples.length) {
      body.append(section('Recorded examples · ' + r.total.toLocaleString()),
        muted('The current game stays paused. Scripts you have applied travel with you. A check refers to the original recording.'));
      for (const row of r.examples) {
        const b = button('', () => playExample(row, r.name), 'trace-example');
        const image = element('img');
        image.loading = 'lazy';
        image.alt = '';
        image.src = row.entrance == null ? '/play/thumb/' + encodeURIComponent(row.save)
          : '/play/trial/' + row.key + '.png';
        image.onerror = () => { image.hidden = true; };
        const who = element('span');
        who.append(element('b', label({ scene: row.actual, save: row.save })), element('small',
          (row.entrance == null ? 'Save ' + row.save.split('.')[0] : 'Room ' + row.scene + ' · entrance ' + row.entrance) +
          ' · ' + (row.phase === 'play' ? 'playing' : 'loading') + ' · frame ' + row.frame +
          (row.changes ? ' · adjusted start' : '')));
        b.append(image, who, element('small', row.checked ? 'mGBA ✓' : row.checked === false ? 'Review' : 'Port'));
        body.append(b);
      }
      const pages = element('div', undefined, 'row');
      if (first) pages.append(button('Previous', () => find(search, Math.max(0, first - 18))));
      if (first + r.examples.length < r.total) pages.append(button('Next examples', () => find(search, first + 18)));
      body.append(pages);
    } else {
      body.append(section('No recorded example yet'), muted(r.trials ?
        'This function did not run in the short survey of ' + r.trials + ' starts. Try it in the current game.' :
        'Record the original checkpoint or build a larger index with tools/studio/play/survey.py.'));
    }
    if (session.checkpoint) body.append(button('Record original ' + session.checkpoint, async () => {
      note.textContent = 'Playing a clean copy in the background…';
      await execute({ action: 'record_example' });
      await find(search);
    }));
  }
  async function open(fn) {
    pane('trace');
    query.value = fn;
    await find(fn);
  }
  function follow(actor, field) {
    request++;
    clearTimeout(timer);
    pane('trace');
    query.value = '';
    target = { ref: actor.ref, field: field.path };
    options.replaceChildren();
    body.replaceChildren(section(actor.name), muted('Current value · ' + field.value + ' (' + field.type + ')'));
    setup(field.path, actor.address);
    note.textContent = 'Follow this field until the value changes across a frame. Leave buttons blank to wait.';
  }
  function present(cmd, result) {
    pane('trace');
    request++;
    clearTimeout(timer);
    body.replaceChildren();
    options.replaceChildren();
    body.scrollTop = 0;
    const w = result.witness;
    if (!w) { note.textContent = 'Stopped before the selected frame.'; return; }
    const field = w.field;
    const path = w.path || [];
    const root = path[0];
    const fn = field ? null : path.at(-1);
    target = field ? null : { name: fn.name };
    if (fn) {
      query.value = fn.name;
      setup(fn.name, fn.address);
    } else {
      query.value = '';
      $('trace-setup').hidden = true;
    }
    const example = result.example;
    const actions = element('div', undefined, 'row');
    if (root) actions.append(button('All examples', () => open(root.name)));
    if (result.undo) actions.append(button('Rewind to ' + result.undo.frame, () => execute({ action: 'restore', id: result.undo.id })));
    body.append(actions);
    if (example && !example.original)
      body.append(muted('This trial ran with your edits. The original survey measured a different build of the scripts.'));
    if (!w.hit) { note.textContent = w.reason + ' · frames ' + w.start + '–' + w.end; return; }
    async function replay(branch) {
      if (example) return playExample(example, root.name, branch.slice(1));
      const now = await session.command({ action: 'pause' });
      if ((now.frame !== result.frame || now.revision !== result.revision) &&
          !confirm('Rewind to the input before this trace? Any later changes will stay behind.')) return;
      await execute({ action: 'restore', id: result.undo.id });
      return execute({ action: 'watch', steps: cmd.steps, path: branch, at: field ? w.frame : cmd.at });
    }
    if (field) {
      note.textContent = 'Frame ' + w.frame + ' · ' + field.actor + ' · ' + field.path;
      const delta = element('div', undefined, 'trace-delta');
      delta.append(element('b', w.before), element('span', '→'), element('b', w.after));
      body.append(delta, muted('Observed at the next frame boundary. The port samples at C calls and returns.'));
      for (const t of w.transitions) {
        body.append(section(t.before + ' → ' + t.after + ' · active calls'));
        if (!t.path.length) body.append(muted('Outside the observed C calls.'));
        t.path.forEach((item, i) => {
          const row = element('div', undefined, 'trace-child');
          row.append(source(item.address, item.name));
          if (i < 12) row.append(button('Replay', () => replay(t.path.slice(0, i + 1))));
          body.append(row);
        });
      }
      if (!w.transitions.length || w.dropped) body.append(muted('The trace could not isolate every change in this frame.'));
      return;
    }
    note.textContent = 'Frame ' + w.frame + ' · ' + (example?.phase === 'load' ? 'during Continue · ' : '') +
      (w.changes.bytes ? w.changes.bytes + ' RAM bytes differ at return' : 'No net change in game RAM');
    if (path.length > 1) {
      const chain = element('div', undefined, 'trace-parents');
      path.slice(0, -1).forEach((item, i) => chain.append(button(item.name, () => replay(path.slice(0, i + 1))), ' › '));
      body.append(chain);
    }
    if (w.context?.chain.length) {
      const script = element('p', 'Called from script ');
      for (const id of w.context.chain) script.append(button(id, () => peek('/scripts#' + id)), ' ');
      body.append(script);
    }
    const changes = w.changes, c = w.children;
    if (changes.fields.length) {
      body.append(section('Changes including nested calls'));
      const table = element('table');
      const header = table.insertRow();
      for (const t of ['Field', 'Entry', 'Return']) header.append(element('th', t));
      for (const f of changes.fields) {
        const row = table.insertRow();
        row.title = f.type + ' · ' + hex(f.address);
        for (const text of [f.path.replace(/^arg0\./, ''), printValue(f, false), printValue(f, true)])
          row.insertCell().textContent = text;
      }
      body.append(table);
    }
    const raw = element('details');
    raw.append(element('summary', 'Arguments, result and memory'));
    raw.append(muted('Port argument slots · ' + w.args.map(hex).join(' ') + ' · result ' + hex(w.result) +
      '. Unused slots can be zero. A void function has no result.'));
    if (w.type) raw.append(muted('First argument · ' + w.type + ' at ' + hex(w.args[0])));
    if (changes.bytes) raw.append(muted(changes.named + ' of ' + changes.bytes + ' changed bytes mapped to fields. ' +
      Object.entries(changes.totals).map(([name, count]) => name + ' ' + count).join(' · ')));
    const bytes = list => list.map(n => hex(n).slice(-2)).join(' ');
    for (const r of changes.runs) raw.append(element('code', hex(r.address) + ' · ' + bytes(r.before) + ' → ' + bytes(r.after)));
    if (c.direct) {
      body.append(section('Direct calls · ' + c.direct), muted('Open C or replay just this call with the same input.'));
      for (const child of c.calls) {
        const row = element('div', undefined, 'trace-child');
        const step = { name: child.name, nth: child.nth };
        row.append(source(child.address, child.name + (child.nth > 1 ? ' · ' + child.nth : '')));
        if (path.length < 12) row.append(button('Replay', () => replay([...path, step])));
        body.append(row);
      }
      if (c.calls.length < c.direct || c.dropped) body.append(muted('Partial list. Showing the first ' + c.calls.length + ' direct calls.'));
    }
    body.append(raw);
  }
  $('view-trace').onclick = run(async () => {
    await session.command({ action: 'pause' });
    pane('trace');
    if (!body.childNodes.length) await open(chosen()?.name || 'Player_Update');
  });
  $('trace-find').onsubmit = event => { event.preventDefault(); run(() => find(query.value))(); };
  query.oninput = () => { request++; clearTimeout(timer); timer = setTimeout(run(() => find(query.value)), 275); };
  $('trace-here').onclick = run(async () => {
    if (!target) return;
    const steps = [{ keys: $('trace-keys').value.trim().toLowerCase(), frames: $('trace-frames').valueAsNumber }];
    await execute({ action: target.field ? 'follow' : 'watch', ...target, steps });
  });
  return { present, reset, open, follow };
}
