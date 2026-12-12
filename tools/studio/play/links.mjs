// Follow the installed script bank. A draft hasn't acquired a cartridge
// address yet, so never scroll to a stale location inside it.
const $ = id => document.getElementById(id);
const node = (tag, text) => Object.assign(document.createElement(tag), { textContent: text });
const role = r => (r.rewardEdited ? 'Changed · ' : '') + r.role.replaceAll('_', ' ') + (r.reviewHelper ? ' (check edited helper)' :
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

export function createLinks({ api, session, source, current, dirty, run, execute, openScript, openRoom, scriptMode, message }) {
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
    const result = await api('links', { query: cmd, edits: state.edits, pickups: state.pickups, rewards: session.publication?.rewards,
      added: (session.project?.texts || []).filter(t => t.id >= 9977).length });
    if ((await session.command({ action: 'room_edits' })).revision !== state.revision)
      throw new Error('Another change landed. Find uses again.');
    return result;
  }
  async function rewards({ id, start, count, spawnMode, choices }) {
    const { variables, revision, pickups } = await session.command({ action: 'pickup_flags' });
    const result = await api('rewards', { id, start, count, spawnMode, choices,
      rewards: session.publication?.rewards, variables: start != null ? variables : undefined });
    if ((await session.command({ action: 'scripts' })).revision !== revision)
      throw new Error('The game changed. Read the table again.');
    if (id == null) result.recent = pickups;
    return result;
  }
  async function swap({ id, row, category, item, expect, when = 'next', from, preview }) {
    if (!['next', 'call'].includes(when) || when === 'call' && !Number.isInteger(from))
      throw new Error('Choose next or supply the script to replay');
    const { revision } = await session.command({ action: 'scripts' });
    const change = await api('swap_reward', { id, row, category, item, expect, rewards: session.publication?.rewards });
    const result = await session.command({ action: 'pickup', item: change.item, revision, preview, from,
      call: when === 'call' });
    return { ...result, before: change.before, after: change.after };
  }
  async function picker(entry, line) {
    const id = entry.pool ?? entry.table, row = entry.poolRow ?? entry.row;
    const token = ++serial;
    const check = !entry.rolled && entry.via === 1131 ? { start: entry.rowStart, count: entry.rowCount } : {};
    const detail = await rewards({ id, ...check, choices: true });
    const { recent } = await session.command({ action: 'scripts' });
    if (token !== serial) return;
    const old = detail.rows[row];
    const form = node('div', '');
    form.id = 'reward-editor';
    const title = node('strong', old.label);
    const n = detail.stockCallers.filter(site => site.rows.includes(row)).length;
    const flagged = old.flag == null ? 'Random draw' : 'Keeps flag ' + old.flag;
    form.append(title, node('small', flagged + ' · ' + n + ' original call site' + (n === 1 ? '' : 's') +
      ' · table ' + id + ', row ' + row));
    if (detail.preview) {
      const p = detail.preview;
      const next = p.selected ? (p.allowed ? 'Next in this list · ' + p.selected.label :
        'Already collected this lap') : 'All rows collected on earlier laps';
      form.append(node('small', next));
    }
    const select = node('select', '');
    select.setAttribute('aria-label', 'Replacement reward');
    const groups = new Map();
    for (const [i, choice] of detail.choices.entries()) {
      if (!groups.has(choice.category)) {
        const group = node('optgroup', '');
        group.label = choice.kind.replace('_', ' ').toUpperCase();
        groups.set(choice.category, group);
        select.append(group);
      }
      const active = choice.category === old.category && choice.item === old.item;
      groups.get(choice.category).append(new Option(choice.label, String(i), active, active));
    }
    const apply = async when => {
      const { category, item } = detail.choices[+select.value];
      if (category === old.category && item === old.item) throw new Error('Choose a different reward.');
      const result = await execute({ action: 'swap_reward', id, row, category, item,
        expect: { category: old.category, item: old.item }, when, from: entry.id });
      message(old.label + ' → ' + result.after.label + (result.replayFrames ?
        ' · replayed ' + result.replayFrames + ' frames' : ' · on the next read'));
      await open({ kind: 'item', category, item });
    };
    const actions = node('div', '');
    const replay = recent.find(r => r.id === entry.id);
    if (replay) actions.append(link('Apply & replay', () => apply('call')));
    actions.append(link('Next read', () => apply('next')), link('Cancel', () => form.remove()));
    form.append(select, node('small', 'This changes the reward everywhere this row is used.'), actions);
    $('reward-editor')?.remove();
    line.after(form);
    list.scrollTop = form.offsetTop - list.offsetTop - 3;
    select.focus({ preventScroll: true });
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
    const label = q.kind === 'rewards' ? entry.label + ' · frame ' + entry.frame : q.kind === 'script' ? entry.label : (entry.name || 'Script ' + entry.id);
    const b = node('button', '');
    const top = node('span', '');
    top.append(node('strong', label), node('small', (entry.edited ? 'Edited · ' : '') +
      entry.id + '/' + entry.line + ' · ' + role(entry)));
    b.append(top, node('code', entry.source.trim()));
    b.onclick = run(() => select(q, r, entry, line));
    line.append(b);
    const next = related(entry);
    if (['rewards', 'script'].includes(q.kind) && next) {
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
    if (entry.kind === 'item' && entry.table != null && entry.row != null)
      line.append(link('Change', () => picker(entry, line)));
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
    if (!count && q.kind === 'rewards') list.append(node('div',
      'No unique match in the current scripts. The table may have changed since the last read.'));
    else if (!count) list.append(node('div', 'No literal references here. Calculated values can still reach this target.'));
    list.scrollTop = 0;
    const footer = $('uses-foot');
    if (r.first) footer.append(link('Earlier', () => open({ ...q, first: Math.max(0, r.first - 50) })));
    footer.append(node('small', q.dynamic ? 'The game chooses the index at runtime.' :
      q.kind === 'rewards' ? 'The script read these rows. Pickup and possession depend on your save.' :
      'Possible paths in the installed scripts. Unapplied drafts are excluded.'));
    if (r.first + r.results.length < count)
      footer.append(link('More', () => open({ ...q, first: r.first + r.results.length })));
    if ((!current() || q.kind === 'rewards') && r.results.length) await select(q, r, r.results[0], list.firstElementChild);
    if (token === serial) tabs(q, r);
  }
  $('uses-back').onclick = run(async () => {
    if (stack.length < 2) return;
    stack.pop();
    await open(stack.at(-1), true);
  });
  $('uses-close').onclick = close;
  $('recent-rewards').onclick = run(() => open({ kind: 'rewards' }));
  $('reward-ips').onclick = run(() => execute({ action: 'export_ips', rewardsOnly: true, download: true }));
  $('find-links').onclick = run(() => current() && open({ kind: 'script', id: current().id }));
  return { query, close, open, rewards, swap };
}
