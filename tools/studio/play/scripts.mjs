// GCL source is compiled by the local project linker. Only the resulting
// procedure and its directory entry enter the running game.
import { createLinks } from './links.mjs';
import { createPlacement } from './placement.mjs';

const $ = id => document.getElementById(id);
const showName = row => row.name?.startsWith('proc_') ? 'Procedure ' + row.id : row.name;
const memoryAddress = n => '0x' + n.toString(16).padStart(8, '0').toUpperCase();
const actions = new Set(['script', 'scripts', 'links', 'rewards', 'swap_reward', 'apply_script', 'revert_script', 'export_ips', 'place_player', 'project', 'apply_scripts', 'direct']);

export function storyContent(project) {
  if (!project) return undefined;
  const { texts, sprites, backdrops, songs, rewards, english } = project;
  if (texts || sprites || backdrops || songs || rewards || english) return { texts, sprites, backdrops, songs, rewards, english };
}

export async function api(action, payload) {
  const response = await fetch('/api/play/script/' + action, {
    method: 'POST', body: JSON.stringify(payload), headers: { 'Content-Type': 'application/json' },
  });
  if (!response.ok && !response.headers.get('content-type')?.includes('application/json'))
    throw new Error('Could not reach the script compiler');
  const data = await response.json();
  if (data.error) throw new Error(data.error);
  return data;
}
function changeText(cmd, previous) {
  if (typeof cmd.source === 'string') return cmd.source;
  if (typeof cmd.find !== 'string' || !cmd.find.length || typeof cmd.replace !== 'string')
    throw new Error('Supply either a complete procedure or find and replace');
  const loc = previous.indexOf(cmd.find);
  if (loc < 0 || previous.indexOf(cmd.find, loc + 1) >= 0)
    throw new Error('The original text must occur exactly once. Read the current source first.');
  return previous.slice(0, loc) + cmd.replace + previous.slice(loc + cmd.find.length);
}

export function createScriptPanel({ session, execute, toast, pane, openRoom }) {
  const drafts = new Map();
  const placement = createPlacement({ session, execute, api, read, sync, toast,
    dirty: id => drafts.has(id), apply: command });
  let current, scene, state, serial = 0, busy = false;
  const source = $('program');
  const opened = () => !$('story').hidden;
  const message = (text, bad = false) => {
    $('build-info').textContent = text;
    $('build-info').classList.toggle('bad', bad);
  };
  const run = f => async (...args) => {
    try { await f(...args); } catch (e) { if (opened()) message(e.message, true); else toast(e.message, true); }
  };

  const links = createLinks({ api, session, source, current: () => current, dirty: id => drafts.has(id),
    run, execute, openScript: open, openRoom, scriptMode, message });

  function actorMode() { pane('actors'); }
  function scriptMode() { pane('script'); }
  function reset(keepDrafts = false) {
    serial++;
    current = state = scene = null;
    if (!keepDrafts) drafts.clear();
    placement.reset();
    links.close();
    $('edit-count').textContent = '';
    $('save-project').hidden = $('export-take').hidden = true;
    actorMode();
  }
  function setScene(id) { scene = id; }
  function birth(a) {
    placement.update(a);
    const origin = a?.origin;
    $('birth').hidden = !origin?.chain.length;
    if ($('birth').hidden) return;
    $('born-at').textContent = 'Frame ' + origin.frame;
    $('chain').replaceChildren();
    origin.chain.forEach((id, i) => {
      const b = document.createElement('button');
      b.title = 'Open procedure ' + id + ' at this call';
      b.textContent = id;
      b.onclick = run(() => open(id, origin.sites[i]));
      if (i) $('chain').append('›');
      $('chain').append(b);
    });
  }
  async function read(id, address) {
    const { edit } = await session.command({ action: 'active', id });
    const base = edit ? {} : await api('source', { id, address });
    const row = { ...base, ...edit, edited: !!edit };
    if (edit) {
      // The last allocation may predate this edit. Only highlight a line
      // if it actually belongs to the currently installed version.
      row.statement = row.packets.filter(p => p.address <= address && address < p.address + p.size)
        .sort((a, b) => a.size - b.size)[0];
    }
    const { values } = await session.command({ action: 'variables', fields: row.variables });
    row.variables.forEach((f, i) => { f.value = values[i]; });
    return row;
  }
  async function refreshVariables() {
    const row = current;
    if (!opened() || busy || !row?.variables.length) return;
    const { values } = await session.command({ action: 'variables', fields: row.variables });
    if (current !== row) return;
    row.variables.forEach((f, i) => { f.value = values[i]; });
    variables(row.variables);
  }
  async function sync() {
    state = await session.command({ action: 'scripts' });
    const count = state.edits.length;
    $('edit-count').textContent = count ? '· ' + count : '';
    const available = !!count || !!session.publication;
    $('patch').disabled = !available || busy;
    $('save-project').hidden = $('export-take').hidden = !available;
    $('save-project').textContent = session.publication ? 'Save project' : 'Save scripts';
    $('export-take').textContent = session.publication ? 'Export trial IPS' : 'Export IPS';
    $('patch').textContent = count ? 'Export IPS (' + count + ')' : 'Export IPS';
    return state;
  }
  function selectors(id) {
    const select = $('recent');
    select.replaceChildren();
    const seen = new Set();
    function add(pid, label) {
      if (!pid || seen.has(pid)) return;
      select.add(new Option(label, String(pid)));
      seen.add(pid);
    }
    add(scene, 'Current scene · ' + scene);
    for (const row of state.edits) add(row.id, 'Edited · ' + showName(row));
    for (const row of state.recent) add(row.id, 'Frame ' + row.frame + ' · ' + row.id);
    add(id, 'Procedure ' + id);
    select.value = String(id);
  }
  function lines() {
    const n = source.value.split('\n').length;
    $('line-numbers').textContent = Array.from({ length: n }, (_, i) => i + 1).join('\n');
    $('line-numbers').scrollTop = source.scrollTop;
  }
  function variables(fields) {
    $('variables').hidden = !fields.length;
    $('variables').replaceChildren(...fields.map(f => {
      const tag = document.createElement('code'), val = document.createElement('b');
      tag.textContent = (f.name ? '$' + f.name : f.storage) + ' ';
      val.textContent = f.value ?? '—';
      tag.title = (f.evidence || f.storage) + (f.count > 1 ? ' · showing the first value' : '');
      tag.append(val);
      return tag;
    }));
  }
  function buttons() {
    const disabled = busy || !current || current.id < 2;
    $('apply').disabled = disabled;
    $('entrance').disabled = disabled || !state?.canReplay;
    $('repeat-input').hidden = !state?.repeatFrames;
    $('replay-call').hidden = !state?.recent.some(r => r.id === current?.id);
    $('replay-call').disabled = disabled;
    $('repeat-input').disabled = disabled;
    $('revert').disabled = busy || !current || (!current.edited && !drafts.has(current.id));
    $('patch-one').hidden = !current?.edited || current.oldSize === 0;
    $('patch-one').disabled = busy || drafts.has(current?.id);
    $('patch').disabled = busy || (!state?.edits.length && !session.publication);
    source.disabled = busy || !current;
    source.readOnly = current?.id < 2;
  }
  async function open(id, address, { pause = true, keepLinks = false, line } = {}) {
    if (busy) return;
    if (!Number.isInteger(id)) throw new Error('Select a script from the list or enter its number');
    if (pause && !session.paused) await session.command({ action: 'pause' });
    if (!keepLinks) links.close();
    scriptMode();
    const stamp = ++serial;
    message('Opening procedure ' + id + '…');
    const [row] = await Promise.all([read(id, address), sync()]);
    if (stamp !== serial) return;
    current = row;
    selectors(id);
    $('procedure').textContent = showName(row);
    $('pid').value = id;
    $('full-script').hidden = row.oldSize === 0;
    $('full-script').href = '/scripts#' + id;
    const call = state.recent.find(t => t.id === id);
    const statement = row.statement;
    const info = [memoryAddress(row.address), row.size + ' bytes', row.edited ? 'Edited' : null,
      statement ? 'Line ' + statement.line + ' · ' + statement.kind : call ? 'Last call at frame ' + call.frame : null];
    $('call-info').textContent = info.filter(Boolean).join('  /  ');
    source.value = drafts.get(id) ?? row.source;
    lines();
    variables(row.variables);
    buttons();
    source.scrollTop = source.scrollLeft = 0;
    if ((line || statement) && !drafts.has(id)) {
      const n = (line || statement.line) - 1;
      const content = source.value.split('\n');
      const start = content.slice(0, n).reduce((a, s) => a + s.length + 1, 0);
      source.focus({ preventScroll: true });
      source.setSelectionRange(start, start + (content[n] || '').length);
      source.scrollTop = Math.max(0, n * 19 - source.clientHeight / 3);
      source.scrollLeft = 0;
    }
    message(id < 2 ? 'The shared entry blocks require an offline build.'
      : 'Apply on the next call, or replay from just before the room loads. Export includes the installed project.');
  }

  async function project() {
    const { edits } = await session.command({ action: 'room_edits' });
    return edits.map(({ id, source }) => ({ id, source })).sort((a, b) => a.id - b.id);
  }
  // A story can include new procedures that call each other. Recheck
  // references across the whole live set, but install only the changes.
  async function compileSet(sources, removed, free, parked = false) {
    let context;
    if (session.project && !parked) {
      const changing = new Set([...sources, ...removed].map(e => e.id));
      context = { texts: session.project.texts, english: session.project.english,
        scripts: (await project()).filter(e => !changing.has(e.id)) };
    }
    if (!sources.length && !context) return [];
    return (await api('compile_many', { edits: sources, free, context })).scripts;
  }
  async function applyAll(cmd, parked = false) {
    const send = parked ? session.parkedCommand : session.command;
    if (busy) throw new Error('A script is already being applied');
    if (!['next', 'entrance', 'here', 'call', undefined].includes(cmd.when)) throw new Error('Choose next, entrance, here or call');
    busy = true;
    buttons();
    const version = serial;
    try {
      const changes = cmd.edits;
      if (!Array.isArray(changes) || !changes.length || changes.length > 256)
        throw new Error('Send the changed procedures, one entry per ID');
      const status = await send({ action: 'scripts' });
      const active = new Set(status.edits.map(e => e.id)), seen = new Set();
      const remove = [], sources = [];
      for (const e of changes) {
        if (!Number.isInteger(e?.id) || seen.has(e.id)) throw new Error('Use one entry per procedure');
        if (drafts.has(e.id)) throw new Error('Save or discard the draft of script ' + e.id + ' first');
        seen.add(e.id);
        if (e.remove === true) {
          if (!active.delete(e.id) || e.source != null) throw new Error('No such installed procedure');
          remove.push({ id: e.id, remove: true });
        } else {
          if (typeof e.source !== 'string') throw new Error('Include the source of script ' + e.id);
          active.add(e.id);
          sources.push({ id: e.id, source: e.source });
        }
      }
      if (active.size > 128) throw new Error('A project can contain up to 128 changes');
      const compiled = await compileSet(sources, remove, status.free, parked);
      const edits = [...remove, ...compiled];
      if (version !== serial) throw new Error('The selected script changed while compiling');
      const latest = await send({ action: 'scripts' });
      if (latest.revision !== status.revision) throw new Error('The project changed during compilation');
      const call = cmd.when === 'call', from = cmd.from;
      const plan = cmd.preview && call ? await send({ action: 'install', edits, call, from, preview: true }) : {};
      if (cmd.preview) return { preview: true, ...plan, changes: edits.map(({ id, size, oldSize, remove }) =>
        ({ id, size, oldSize, remove })) };
      const result = await send({ action: 'install', edits, call, from,
        entrance: ['here', 'entrance'].includes(cmd.when), repeat: cmd.when === 'here' });
      if (!parked) await sync();
      return result;
    } finally {
      busy = false;
      buttons();
    }
  }
  async function command(cmd, position) {
    if (cmd.action === 'rewards') return links.rewards(cmd);
    if (cmd.action === 'swap_reward') {
      if (busy) throw new Error('Wait for the current script change');
      busy = true;
      try {
        const result = await links.swap(cmd);
        if (!cmd.preview) await sync();
        return result;
      } finally { busy = false; buttons(); }
    }
    if (cmd.action === 'links') return links.query(cmd);
    if (cmd.action === 'project') return { ...session.publication, edits: await project(), save: session.checkpoint };
    if (cmd.action === 'direct') {
      const { sprites, backdrops } = session.publication || {};
      if (!sprites || !backdrops) throw new Error('Open a project with a scene and cast first');
      const { entry, changes, expect, preview, seek, when = 'call' } = cmd;
      if (!['call', 'next'].includes(when)) throw new Error('Choose call or next');
      if (seek != null && (changes || preview || when === 'next')) throw new Error('Seek separately from editing');
      const status = await session.command({ action: 'scripts' });
      const origin = status.recent.find(r => r.id === entry)?.frame;
      const version = status.revision;
      const scripts = await project();
      const { edits, ...shot } = await api('direct', { project: { scripts, sprites, backdrops }, entry, changes, expect,
        thumbnails: !!cmd.thumbnails });
      if ((await session.command({ action: 'scripts' })).revision !== version)
        throw new Error('The project changed. Read the scene again.');
      shot.called = origin;
      if (origin != null) shot.tick = status.frame - origin - 1;
      if (seek != null) {
        if (!Number.isInteger(seek) || seek < 0 || seek > shot.scene.cues.at(-1).at)
          throw new Error('Choose a tick inside the scene');
        return { ...shot, ...await session.command({ action: 'seek_call', from: entry, tick: seek }) };
      }
      if (!edits.length) return shot;
      const result = await applyAll({ edits, when, from: entry, preview });
      if (!preview && opened() && current) await open(current.id, undefined, { pause: false });
      return { ...result, ...shot };
    }
    if (cmd.action === 'apply_scripts') {
      const result = await applyAll(cmd);
      if (!cmd.preview && opened() && current) await open(current.id, undefined, { pause: false });
      return result;
    }
    if (cmd.action === 'place_player') return placement.command(cmd);
    if (cmd.action === 'scripts') return sync();
    if (cmd.action === 'script') {
      const row = await read(cmd.id, cmd.address);
      const { packets, entry, ...small } = row;
      return cmd.packets ? row : small;
    }
    if (cmd.action === 'export_ips') {
      // Fetch one consistent snapshot even when there are more scripts
      // than the worker can queue commands.
      const edits = await project();
      const courses = session.courses, gear = cmd.coursesOnly ? undefined : session.project?.gear;
      if (cmd.coursesOnly && !courses) throw new Error('Open a course project first');
      if (cmd.dataOnly && !session.publication) throw new Error('Open a project with data first');
      const dataOnly = cmd.coursesOnly || cmd.dataOnly || cmd.rewardsOnly;
      const content = cmd.coursesOnly ? undefined : storyContent(session.publication);
      let request = { edits: dataOnly ? [] : edits, courses, gear, content };
      if (cmd.rewardsOnly) {
        if (cmd.coursesOnly || !content?.rewards?.length) throw new Error('Choose a project with reward edits');
        request = { edits: [], content: { rewards: content.rewards } };
      }
      if (cmd.inPlace !== undefined) {
        const ids = cmd.inPlace;
        if (dataOnly || !Array.isArray(ids) || !ids.length || !ids.every(Number.isInteger) ||
            new Set(ids).size !== ids.length) throw new Error('Choose individual script IDs without a data export');
        const selected = edits.filter(e => ids.includes(e.id));
        if (selected.length !== ids.length) throw new Error('Apply every selected script before exporting');
        request = { fixed: true, edits: selected };
      }
      const { patch, ...receipt } = await api('export', request);
      if (cmd.inPlace) receipt.procedures = cmd.inPlace;
      if (cmd.download) {
        const a = document.createElement('a');
        a.download = cmd.rewardsOnly ? 'boktai3-rewards.ips' : cmd.inPlace ? 'boktai3-script-' + cmd.inPlace.slice(0, 6).join('-') + '.ips' :
          !session.publication ? 'boktai3-scripts.ips' : !dataOnly ? 'boktai3-trial.ips' :
          content ? 'boktai3-assets.ips' : gear ? courses ? 'boktai3-data.ips' : 'boktai3-gear.ips' : 'boktai3-course.ips';
        a.href = 'data:application/octet-stream;base64,' + patch;
        a.click();
      }
      if (!opened()) toast('Exported ' + receipt.bytes + ' bytes of changes.');
      message('Exported ' + receipt.bytes + ' bytes. A copy and its sources are in ' + receipt.directory + '.');
      return receipt;
    }
    if (busy) throw new Error('A script is already being applied');
    if (!Number.isInteger(cmd.id) || cmd.id < 2) throw new Error('Choose a procedure other than main or the shared entry');
    busy = true;
    buttons();
    const version = serial;
    let result;
    try {
      message('Compiling the replacement…');
      if (!['here', 'entrance', 'next', 'call', undefined].includes(cmd.when)) throw new Error('Choose next, entrance, here or call');
      const id = cmd.id, repeat = cmd.when === 'here', entrance = repeat || cmd.when === 'entrance';
      const status = await sync();
      let edit = { id, remove: true };
      if (cmd.action === 'apply_script') {
        const previous = await read(id);
        if (cmd.expectAddress != null && cmd.expectAddress !== previous.address)
          throw new Error('This script has changed. Refresh the room and try again.');
        const text = changeText(cmd, previous.source);
        if (text === previous.source) throw new Error('The script is unchanged');
        if (drafts.has(id) && drafts.get(id) !== text) throw new Error('This tab has a different draft for the same script');
        const [compiled] = await compileSet([{ id, source: text }], [], status.free);
        if (cmd.preview) {
          message('Compiled ' + compiled.size + ' bytes. The game is unchanged.');
          const plan = cmd.when === 'call' ? await session.command({ action: 'install', edit: compiled,
            call: true, from: cmd.from, preview: true }) : {};
          return { id, preview: true, ...plan, size: compiled.size, oldSize: previous.size, source: text };
        }
        edit = { ...compiled, source: text, placement: position };
      } else if (session.project) {
        await compileSet([], [edit], status.free);
      }
      if (version !== serial) throw new Error('The selected script changed while compiling');
      message(entrance ? 'Playing the entrance…' : 'Installing the new procedure…');
      result = await session.command({ action: 'install', edit, entrance, repeat, call: cmd.when === 'call', from: cmd.from });
      drafts.delete(id);
    } finally {
      busy = false;
      buttons();
    }
    if (opened() && cmd.action === 'revert_script' && current?.oldSize === 0) {
      current = null;
      actorMode();
      await sync();
    } else if (opened()) await open(cmd.id, undefined, { pause: false });
    else await sync();
    const notice = cmd.action === 'revert_script' ? 'Original script restored' :
      result.replayFrames ? 'Replayed ' + result.replayFrames + ' frames from script ' + result.from :
      (cmd.when === 'here' ? 'Replayed your controls' : cmd.when === 'entrance' ? 'Replayed the entrance' : 'Installed for the next call');
    message(notice + '. Use the saved frame to undo.');
    if (!opened()) toast(notice);
    return result;
  }
  $('view-actors').onclick = run(async () => { actorMode(); await execute({ action: 'pause' }); });
  $('view-script').onclick = run(() => open(current?.id || scene));
  $('recent').onchange = run(() => open(Number($('recent').value)));
  $('by-id').onsubmit = e => { e.preventDefault(); run(() => open(Number($('pid').value)))(); };
  $('full-script').onclick = e => { e.preventDefault(); peek(e.currentTarget.href); };
  source.onscroll = () => { $('line-numbers').scrollTop = source.scrollTop; };
  source.oninput = () => {
    if (source.value === current.source) drafts.delete(current.id);
    else drafts.set(current.id, source.value);
    lines();
    buttons();
  };
  for (const [button, when] of [['apply', 'next'], ['replay-call', 'call'], ['entrance', 'entrance'], ['repeat-input', 'here']]) {
    $(button).onclick = run(() => execute({ action: 'apply_script', id: current.id, source: source.value, when }));
  }
  $('revert').onclick = run(async () => {
    if (drafts.delete(current.id)) return open(current.id);
    await execute({ action: 'revert_script', id: current.id, when: state?.canReplay ? 'entrance' : 'next' });
  });
  $('patch-one').onclick = run(() => execute({ action: 'export_ips', inPlace: [current.id], download: true }));
  $('export-take').onclick = $('patch').onclick = run(() => execute({ action: 'export_ips', download: true }));
  return { sync, setScene, birth, reset, command, open, links, project, refreshVariables, get busy() { return busy; }, handles: cmd => actions.has(cmd.action),
    bringBack: edits => applyAll({ edits, when: 'next' }, true),
    get draftCount() { return drafts.size; },
    get dirty() { return drafts.size || state?.edits.length || session.hasLiveData; },
    async restored() {
      await sync();
      if (opened() && current) await open(current.id);
    } };
}
