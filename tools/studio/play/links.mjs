// Follow the installed script bank. A draft hasn't acquired a cartridge
// address yet, so never scroll to a stale location inside it.
const $ = id => document.getElementById(id);
const node = (tag, text) => Object.assign(document.createElement(tag), { textContent: text });
const role = r => r.role.replaceAll('_', ' ') + (r.reviewHelper ? ' (check edited helper)' :
  r.via ? ' via ' + r.via : '');

function related(r) {
  switch (r.kind) {
    case 'actor': case 'native': return { kind: r.kind, key: r.key };
    case 'text': return { kind: 'text', text: r.text };
    case 'item': return { kind: 'item', category: r.category, item: r.item };
    case 'field': return { kind: 'field', field: r.field || r.storage, index: r.index ?? undefined };
    case 'procedure': return { kind: 'procedure', id: r.target };
  }
}

export function createLinks({ api, session, source, current, dirty, run, openScript, openRoom, scriptMode, message }) {
  const box = $('uses'), list = $('uses-list');
  let serial = 0;
  const stack = [];
  function close() {
    ++serial;
    stack.length = 0;
    box.hidden = true;
  }
  async function query(cmd) {
    const state = await session.command({ action: 'room_edits' });
    const result = await api('links', { query: cmd, edits: state.edits,
      added: (session.project?.texts || []).filter(t => t.id >= 9977).length });
    if ((await session.command({ action: 'room_edits' })).revision !== state.revision)
      throw new Error('Another change landed. Find uses again.');
    return result;
  }
  function link(text, action) {
    const b = node('button', text);
    b.className = 'link';
    b.onclick = run(action);
    return b;
  }
  function tabs(q, r) {
    const tab = $('uses-tabs');
    tab.replaceChildren();
    const row = current();
    if (row) {
      tab.append(link('This script · ' + row.id, () => open({ kind: 'script', id: row.id })),
        link('Callers', () => open({ kind: 'procedure', id: row.id })));
      if (!dirty(row.id)) tab.append(link('Selected line', () => open({
        kind: 'script', id: row.id, line: source.value.slice(0, source.selectionStart).split('\n').length,
      })));
    }
    if (r.dynamicTotal) {
      tab.append(link(q.dynamic ? 'Exact · ' + r.total : 'Possible · ' + r.dynamicTotal,
        () => open({ ...q, dynamic: !q.dynamic, first: 0 })));
    }
  }
  async function select(q, r, entry, button) {
    await openScript(entry.id, entry.address, { line: entry.line, keepLinks: true });
    for (const el of list.children) el.classList.toggle('shown', el === button);
    if (dirty(entry.id)) message('This draft differs from the installed script. The links refer to the installed version.');
    tabs(q, r);
  }
  function result(q, r, entry) {
    const line = node('div', '');
    const label = q.kind === 'script' ? entry.label : (entry.name || 'Script ' + entry.id);
    const b = node('button', '');
    const top = node('span', '');
    top.append(node('strong', label), node('small', (entry.edited ? 'Edited · ' : '') +
      entry.id + '/' + entry.line + ' · ' + role(entry)));
    b.append(top, node('code', entry.source.trim()));
    b.onclick = run(() => select(q, r, entry, line));
    line.append(b);
    const next = related(entry);
    if (q.kind === 'script' && next) {
      line.append(link('Uses', () => open(next)));
      if (entry.kind === 'procedure') line.append(link('Open', async () => {
        await openScript(entry.target, null, { keepLinks: true });
        await open({ kind: 'script', id: entry.target });
      }));
    } else {
      line.append(link('Links', async () => {
        await select(q, r, entry, line);
        await open({ kind: 'script', id: entry.id, line: entry.line });
      }));
    }
    if (entry.scenes?.length === 1) {
      const id = entry.scenes[0];
      line.append(link('Room ' + id, () => openRoom(id, entry)));
    }
    return line;
  }
  async function open(q, back = false) {
    if (!session.paused) await session.command({ action: 'pause' });
    const token = ++serial;
    scriptMode();
    box.hidden = false;
    $('uses-title').textContent = 'Reading installed scripts…';
    $('uses-item').hidden = true;
    $('uses-back').hidden = !stack.length;
    list.replaceChildren();
    $('uses-tabs').replaceChildren();
    $('uses-foot').replaceChildren();
    let r;
    try { r = await query(q); }
    catch (e) {
      if (token !== serial) return;
      $('uses-title').textContent = 'Could not follow this link';
      throw e;
    }
    if (token !== serial) return;
    if (!back) {
      if (stack.length === 30) stack.shift();
      stack.push(q);
    }
    const count = q.dynamic ? r.dynamicTotal : r.total;
    const to = q.kind === 'script' ? (q.line ? ' · line ' + q.line : '') : q.dynamic ? ' · possible uses' : '';
    $('uses-title').textContent = r.label + to + ' · ' + count;
    if (r.icon) {
      const [hash, index] = r.icon.split('/');
      spriteThumb('spr', hash, 26, { frame: +index }).then(canvas => {
        if (token === serial && canvas) $('uses-title').prepend(canvas);
      }).catch(() => {});
    }
    $('uses-back').hidden = stack.length < 2;
    if (r.atlas) {
      $('uses-item').href = '/atlas#item:' + r.atlas;
      $('uses-item').hidden = false;
    }
    list.replaceChildren(...r.results.map(row => result(q, r, row)));
    if (!count) list.append(node('div', 'No literal references here. Calculated values can still reach this target.'));
    list.scrollTop = 0;
    const footer = $('uses-foot');
    if (r.first) footer.append(link('Earlier', () => open({ ...q, first: Math.max(0, r.first - 50) })));
    footer.append(node('small', q.dynamic ? 'The game chooses the index at runtime.' :
      'Possible paths in the installed scripts. Unapplied drafts are excluded.'));
    if (r.first + r.results.length < count)
      footer.append(link('More', () => open({ ...q, first: r.first + r.results.length })));
    if (!current() && r.results.length) await select(q, r, r.results[0], list.firstElementChild);
    if (token === serial) tabs(q, r);
  }
  $('uses-back').onclick = run(async () => {
    if (stack.length < 2) return;
    stack.pop();
    await open(stack.at(-1), true);
  });
  $('uses-close').onclick = close;
  $('find-links').onclick = run(() => current() && open({ kind: 'script', id: current().id }));
  return { query, close, open };
}
