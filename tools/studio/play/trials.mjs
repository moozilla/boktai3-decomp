// Park one paused worker while another runs Continue on a temporary save.
// Slot edits can travel between the two. Actor memory and progress stay put.
const $ = id => document.getElementById(id);

export function differences(before, after) {
  const old = new Map(before.map(e => [e.id, e.source]));
  const result = [];
  for (const e of after) {
    if (e.source !== old.get(e.id)) result.push(e);
    old.delete(e.id);
  }
  for (const id of old.keys()) result.push({ id, remove: true });
  return result;
}

export function createTrials({ session, scripts, mods, pictures, reset, catalog, api, execute, run, toast }) {
  let parked, busy = false;
  function clear() {
    parked = null;
    $('trip').hidden = true;
  }
  function hasFrames(history) {
    return history.marks.some(m => !m.automatic);
  }
  async function confirmExit(returning, keep) {
    if (!parked) return true;
    const { history } = await session.command({ action: 'history' });
    const losing = [];
    if (hasFrames(history)) losing.push('the frames you kept in this trial');
    if (mods.active) losing.push('the running trial mod');
    if (returning && !keep && differences(parked.edits, await scripts.project()).length)
      losing.push('the trial’s script edits');
    return !losing.length || confirm('Leave behind ' + losing.join(' and ') + '?');
  }
  function restored() {
    if (!parked) return;
    reset(true);
    for (const [id, image] of parked.pictures) pictures.set(id, image);
    clear();
  }
  async function start(cmd, current, edits) {
    const save = cmd.save || session.checkpoint || catalog().checkpoints[0]?.name;
    const first = !parked;
    const trial = await api('stage', { scene: cmd.scene, entrance: cmd.entrance, save, edits });
    const back = parked || { scene: current.scene, frame: current.frame, edits, pictures: new Map(pictures),
      thumbnail: $('screen').toDataURL() };
    $('message').textContent = 'Trying room ' + cmd.scene + ' from a temporary copy of ' + save + '…';
    $('build').hidden = true;
    $('loading').hidden = false;
    let state;
    try {
      state = await session.boot(save, catalog().javascript, trial);
    } finally {
      $('loading').hidden = true;
    }
    if (first) parked = back;
    reset(true);
    $('trip').hidden = false;
    const caller = trial.setup.caller;
    const invoked = caller && (await session.command({ action: 'scripts' })).recent.find(r => r.id === cmd.scene)?.frame;
    $('trial-room').textContent = caller ? 'Trial · ' + caller + ' → ' + cmd.scene :
      'Trial · ' + trial.setup.scene + ' · entrance ' + trial.setup.entrance;
    $('parked-info').textContent = 'Room ' + parked.scene + ' is paused at frame ' + parked.frame +
      '. You can return with the script changes. Progress stays separate.';
    await scripts.restored();
    return { ...state, trial: trial.setup, base: save, arrived: state.scene === cmd.scene, invoked,
      parked: { scene: parked.scene, frame: parked.frame }, scripts: edits.map(e => e.id) };
  }
  async function finish(cmd, edits) {
    const changes = differences(parked.edits, edits);
    if (changes.length && !cmd.keepScripts && !cmd.discard)
      throw new Error('Keep the trial script edits or explicitly discard them before returning.');
    // Validate and install before closing the trial. A conflict leaves the
    // trial available so the author can still edit or export it.
    let installed;
    if (changes.length && cmd.keepScripts) {
      installed = await scripts.bringBack(changes);
      parked.pictures.set(installed.undo.id, parked.thumbnail);
    }
    session.leaveTrial();
    restored();
    await scripts.restored();
    const state = await session.command({ action: 'view' });
    if (installed) toast('Scripts carried back. Changes take effect on the next call.');
    return { ...state, broughtBack: installed?.changedIds || [], undo: installed?.undo };
  }
  async function command(cmd) {
    if (busy) throw new Error('A room is already loading');
    if (cmd.action === 'end_trial' && !parked) throw new Error('There is no parked game');
    busy = true;
    try {
      const current = await session.command({ action: 'pause' });
      if (parked && !cmd.discard) {
        const { history } = await session.command({ action: 'history' });
        if (hasFrames(history) || mods.active)
          throw new Error('Leaving the trial discards its kept frames and live mod. Confirm before continuing.');
      }
      const edits = await scripts.project();
      return cmd.action === 'stage' ? await start(cmd, current, edits) : await finish(cmd, edits);
    } finally {
      busy = false;
    }
  }

  $('try-room').onclick = run(async () => {
    if (!await confirmExit(false, false)) return;
    await execute({ action: 'stage', scene: Number($('try-room').dataset.room),
      entrance: Number($('arrival').value), save: $('trial-base').value, discard: true });
  });
  for (const [id, keep] of [['end-trial', false], ['bring-back', true]]) {
    $(id).onclick = run(async () => {
      if (!await confirmExit(true, keep)) return;
      await execute({ action: 'end_trial', keepScripts: keep, discard: true });
    });
  }
  $('save-project').onclick = run(async () => {
    const edits = await scripts.project();
    if (!edits.length) throw new Error('Apply a script before saving');
    const a = document.createElement('a');
    a.download = 'boktai3-scripts.json';
    a.href = URL.createObjectURL(new Blob([JSON.stringify(edits, null, 2) + '\n'], { type: 'application/json' }));
    a.click();
    setTimeout(() => URL.revokeObjectURL(a.href), 30000);
  });
  $('load-project').onclick = () => $('project-file').click();
  $('project-file').onchange = run(async event => {
    const [file] = event.target.files;
    event.target.value = '';
    if (!file) return;
    if (file.size > 1024 * 1024) throw new Error('Open a script file smaller than 1 MiB');
    const edits = JSON.parse(await file.text());
    const request = { action: 'apply_scripts', edits };
    await execute({ ...request, preview: true });
    const ids = edits.map(e => e.id);
    if (!confirm('Apply ' + ids.length + ' scripts to this session?\n\n' + ids.join(', ') +
      '\n\nOther edits will stay in place. Use the saved frame to undo.')) return;
    await execute(request);
    toast('Scripts loaded. They take effect on the next call or room trial.');
  });
  return { command, clear, restored, get busy() { return busy; } };
}
