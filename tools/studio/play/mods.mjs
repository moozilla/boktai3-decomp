import { examples } from './examples.mjs';
const $ = id => document.getElementById(id);
const docs = 'Port only. Rewind restores the JavaScript and its state. IPS files carry scene scripts.';
const editable = ['mod-name', 'mod-code', 'mod-data', 'mod-watch'];

export function createModPanel({ session, execute, pane, toast }) {
  let draft = false, active = null, available = false;
  const note = (text, bad = false) => {
    $('mod-info').textContent = text;
    $('mod-info').classList.toggle('bad', bad);
  };
  const run = f => async (...args) => {
    try { await f(...args); }
    catch (e) { if ($('mods').hidden) toast(e.message, true); else note(e.message, true); }
  };
  function load(spec) {
    $('mod-name').value = spec.name || '';
    $('mod-code').value = spec.source || '';
    $('mod-data').value = JSON.stringify(spec.options || {}, null, 2);
    $('mod-watch').value = JSON.stringify(spec.watch || {}, null, 2);
    const index = examples.findIndex(e => e.source === spec.source);
    $('mod-examples-list').value = index;
    $('mod-about').textContent = examples[index]?.about || 'Edit a JavaScript function that runs once per input frame.';
    draft = false;
    note(docs);
  }
  function read() {
    try {
      return { name: $('mod-name').value, source: $('mod-code').value, options: JSON.parse($('mod-data').value),
        watch: JSON.parse($('mod-watch').value) };
    } catch (e) {
      $('mod-params').open = true;
      throw new Error('Check the JSON in Options and fields. ' + e.message);
    }
  }
  function update(s) {
    if (s.jsReady === undefined) return;
    available = s.jsReady;
    active = s.liveMod;
    if (s.mod && !draft) load(s.mod);
    $('mod-setup').hidden = available;
    $('mod-preview').disabled = $('mod-apply').disabled = !available;
    $('mod-restore').disabled = !active;
    $('mod-keep').disabled = !active;
    $('mod-dot').textContent = active ? '●' : '';
    $('mod-bar').hidden = !active;
    if (!active) return;
    $('active-mod').textContent = active.name;
    $('mod-note').textContent = active.error || active.status || (s.paused ? 'Paused' : 'Running');
    $('mod-bar').classList.toggle('error', !!active.error);
    if (active.error) note(active.error + ' The mod has stopped.', true);
  }
  function reset() {
    active = null;
    $('mod-bar').hidden = true;
    $('mod-keep').checked = false;
    if (!draft) load(examples[0]);
  }
  const select = $('mod-examples-list');
  select.add(new Option('Custom source', '-1'));
  examples.forEach((example, i) => select.add(new Option(example.name, String(i))));
  select.onchange = () => {
    if (draft && !confirm('Replace the unsaved draft in the editor?')) { select.value = '-1'; return; }
    load(examples[Number(select.value)] || { name: 'My mod', source: '' });
  };
  editable.forEach(id => {
    $(id).oninput = () => {
      draft = true;
      if (id === 'mod-code') { select.value = '-1'; $('mod-about').textContent = 'Draft · Test on a copy of the current frame.'; }
    };
  });
  async function restore() {
    if (active && !draft && !$('mods').hidden) await session.command({ action: 'mod' });
  }
  $('view-mods').onclick = run(async () => { pane('mods'); await restore(); });
  $('mod-restore').onclick = run(async () => {
    if (draft && !confirm('Replace the draft with the active mod?')) return;
    draft = false;
    await restore();
  });
  $('mod-help').onclick = () => $('mod-guide').showModal();
  $('mod-preview').onclick = run(async () => {
    const result = await execute({ action: 'install_mod', ...read(), preview: true, keepState: $('mod-keep').checked });
    note('Test passed on the current frame. ' + result.writes.length + ' field changes · ' + result.drawings +
      ' draw calls' + (result.status ? ' · ' + result.status : ''));
  });
  $('mod-apply').onclick = run(async () => {
    await execute({ action: 'install_mod', ...read(), play: true, keepState: $('mod-keep').checked });
    draft = false;
    $('screen').focus({ preventScroll: true });
    note(docs);
  });
  $('stop-now').onclick = run(async () => {
    await execute({ action: 'remove_mod' });
    toast('Mod stopped. Restore its starting frame to undo its changes.');
  });
  $('mod-save').onclick = run(() => {
    const spec = read();
    const url = URL.createObjectURL(new Blob([JSON.stringify(spec, null, 2) + '\n'], { type: 'application/json' }));
    const a = document.createElement('a');
    a.download = (spec.name.replace(/[^a-zA-Z0-9_-]+/g, '-') || 'studio') + '.json';
    a.href = url;
    a.click();
    setTimeout(() => URL.revokeObjectURL(url), 2000);
    draft = false;
  });
  $('mod-open').onclick = () => {
    if (!draft || confirm('Replace the unsaved draft?')) $('mod-file').click();
  };
  $('mod-file').onchange = run(async () => {
    const file = $('mod-file').files[0];
    if (!file) return;
    $('mod-file').value = '';
    if (file.size > 100000) throw new Error('Use a mod file under 100 KB');
    const spec = JSON.parse(await file.text());
    if (typeof spec?.source !== 'string' || typeof spec.name !== 'string') throw new Error('Choose a Studio mod JSON file');
    load(spec);
    draft = true;
    note('Opened for review. Test a frame or apply when ready.');
  });
  reset();
  return { reset, update, restore, get active() { return active; }, get dirty() { return !!active || draft; } };
}
