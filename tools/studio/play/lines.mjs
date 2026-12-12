// Use the game's own lookups to find a line. Replay the surrounding
// inputs after a change so the real window remeasures and draws its text.
const $ = id => document.getElementById(id);
const plain = text => text.replace(/<[^>]+>/g, '').replace(/\s+/g, ' ').trim();

export function createLines({ api, session, scripts, execute, pane, run }) {
  let current, busy = false, generation = 0;
  const drafts = new Map();
  const editor = $('word-source');
  const status = (text, bad = false) => {
    $('word-status').textContent = text;
    $('word-status').classList.toggle('bad', bad);
  };
  function bank() {
    const { english, texts } = session.publication || {};
    return { english, texts };
  }
  async function inspect(cmd) {
    const { reads, frame } = await session.command({ action: 'lines' });
    const ids = cmd.ids || reads.map(r => r.id);
    const { lines, language } = await api('lines', { ids, search: cmd.search, ...bank() });
    const found = new Map(reads.map(r => [r.id, r]));
    return { frame, language, lines: lines.map(r => ({ ...r, ...found.get(r.id) })) };
  }
  async function rewrite(cmd) {
    if (busy || scripts.busy) throw new Error('Wait for the current edit to finish');
    if (!['here', 'next', undefined].includes(cmd.when)) throw new Error('Choose here or next');
    if (drafts.has(cmd.id) && drafts.get(cmd.id) !== cmd.text)
      throw new Error('There is a different draft in this tab');
    busy = true;
    try {
      if (!cmd.preview && !session.paused) await session.command({ action: 'pause' });
      const frame = session.frame;
      const { id, text, expect } = cmd;
      const item = await api('word', { id, text, expect, ...bank() });
      if (!cmd.preview && session.frame !== frame) throw new Error('The game moved. Try again.');
      const result = await session.command({ action: 'word', item, preview: cmd.preview, when: cmd.when });
      if (!cmd.preview) {
        drafts.delete(id);
        await scripts.sync();
        if (!$('words').hidden) await show(id);
      }
      return { ...result, before: item.before, after: item.text, bytes: item.bytes, widths: item.widths };
    } finally {
      busy = false;
      buttons();
    }
  }
  function buttons() {
    const changed = current && editor.value !== current.text;
    $('word-here').disabled = busy || !changed || current.frame == null;
    $('word-next').disabled = busy || !changed;
    $('word-reset').textContent = changed ? 'Discard draft' : 'Original';
    $('word-reset').title = changed ? 'Discard these unsaved changes' : 'Put the original line in the editor';
    $('word-reset').disabled = busy || !current || !changed && !current.original;
  }
  function choose(line) {
    current = line;
    for (const b of $('word-list').children) b.setAttribute('aria-pressed', +b.dataset.id === current?.id);
    $('word-fields').hidden = !line;
    if (!line) {
      status('No matching lines. Try a shorter phrase or open a message in the game.');
      return;
    }
    $('word-id').textContent = 'Text ' + line.id;
    $('word-call').hidden = !line.caller;
    $('word-call').textContent = line.caller ? 'Script ' + line.caller + ' ↗' : '';
    $('word-call').onclick = run(() => scripts.open(line.caller));
    $('word-original').textContent = line.japanese ?
      line.japanese.replace(/<\/?(?:WEIGHT|LABEL|NONSEL|ALTER|UVMOJI)(?:=[^>]+)?>/g, '') :
      'New dialogue in this project';
    $('word-original').title = line.japanese || '';
    $('word-original').lang = line.japanese ? 'ja' : 'en';
    editor.value = drafts.get(line.id) ?? line.text;
    status(line.frame != null ? 'Read on frame ' + line.frame + '. Replay to see it in the same window.' :
      'This line has no recent lookup. Apply it for the next time it appears.');
    buttons();
  }
  async function show(id) {
    const stamp = ++generation;
    const q = $('word-query').value.trim();
    const request = /^\d+$/.test(q) ? { ids: [+q] } : { search: q };
    const value = await inspect(request);
    if (generation !== stamp) return;
    const lines = value.lines.filter(r => plain(r.text) || r.id === id);
    $('words-heading').textContent = q ? 'Search results' : 'Recent text';
    $('word-list').replaceChildren(...lines.map(r => {
      const button = document.createElement('button');
      const key = document.createElement('span');
      button.dataset.id = r.id;
      key.textContent = r.id;
      button.append(key, plain(r.text) || 'Message controls');
      button.onclick = () => choose(r);
      return button;
    }));
    choose(lines.find(row => row.id === id) || lines[0]);
  }
  $('view-words').onclick = run(async () => {
    pane('words');
    if (!session.paused) await execute({ action: 'pause' });
    $('word-query').value = '';
    await show();
  });
  $('word-recent').onclick = run(async () => {
    $('word-query').value = '';
    await show();
  });
  $('word-find').onsubmit = e => {
    e.preventDefault();
    run(() => show())();
  };
  editor.oninput = () => {
    if (editor.value === current.text) drafts.delete(current.id);
    else drafts.set(current.id, editor.value);
    buttons();
  };
  $('word-reset').onclick = () => {
    editor.value = drafts.has(current.id) ? current.text : current.original;
    editor.oninput();
  };
  for (const when of ['here', 'next']) $('word-' + when).onclick = run(async () => {
    status('Checking the new wording…');
    try {
      const result = await execute({ action: 'rewrite', id: current.id, text: editor.value, expect: current.text, when });
      status(result.replayFrames ? 'Replayed ' + result.replayFrames + ' frames. Select the saved frame to undo.' :
        'Saved for the next lookup. Select the saved frame to undo.');
    } catch (e) { status(e.message, true); }
  });
  return { inspect, rewrite, get busy() { return busy; }, get dirty() { return drafts.size > 0; },
    reset() { generation++; current = null; drafts.clear(); },
    async restored() { if (!$('words').hidden) await show(current?.id); } };
}
