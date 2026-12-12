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
    $('course-tools').hidden = true;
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
    if (session.courses) losing.push('the current ride and its course edits');
    if (returning && !keep && !session.courses && differences(parked.edits, await scripts.project()).length)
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
    let save = cmd.save || session.checkpoint || catalog().checkpoints[0]?.name;
    const first = !parked;
    const query = cmd.action === 'example' ? { name: cmd.name, key: cmd.key, phase: cmd.phase, inside: cmd.inside }
      : { scene: cmd.scene, entrance: cmd.entrance, save, assist: cmd.assist };
    const course = cmd.action === 'try_course';
    if (course) {
      const wanted = cmd.project?.save || '0071.sav';
      save = catalog().checkpoints.some(row => row.name === wanted) ? wanted :
        catalog().checkpoints.find(row => row.name === 'ShinBok2.sav')?.name || save;
    }
    const trial = course ? await api('course', { save, project: cmd.project }) : await api('stage', { ...query, edits });
    const example = trial.example;
    let path;
    if (example) {
      save = example.save;
      path = [{ name: cmd.name }, ...(cmd.inside || [])];
      if (example.phase === 'load') trial.watch = path;
    }
    const scene = trial.setup?.scene ?? example?.scene ?? cmd.scene;
    const back = parked || { scene: current.scene, frame: current.frame, edits, pictures: new Map(pictures),
      thumbnail: $('screen').toDataURL() };
    $('message').textContent = 'Trying room ' + scene + ' from a temporary copy of ' + save + '…';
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
    const caller = trial.setup?.caller;
    const invoked = caller && (await session.command({ action: 'scripts' })).recent.find(r => r.id === scene)?.frame;
    $('trial-room').textContent = !trial.setup ? 'Trial · ' + save : caller ? 'Trial · ' + caller + ' → ' + scene :
      'Trial · ' + trial.setup.scene + ' · entrance ' + trial.setup.entrance;
    $('bring-back').hidden = course;
    $('course-tools').hidden = !course;
    if (course) {
      $('trial-room').textContent = 'Coffin Bike · ' + trial.setup.course;
      $('ride-edit').href = '/bike?id=' + trial.setup.course;
      $('parked-info').textContent = (trial.setup.staged ? 'Trial from a copy of ' + save + '. ' : '') +
        'Hold A and S for L + R, then steer with ↑ and ↓. Export just the course or include the launch scripts.';
    } else $('parked-info').textContent = 'Room ' + parked.scene + ' is paused at frame ' + parked.frame +
      '. You can return with the script changes. Progress stays separate.';
    if (trial.setup?.changes?.length) $('parked-info').textContent += ' Trial only · ' +
      trial.setup.changes.map(x => x.name + ' ' + x.before + ' → ' + x.after).join(', ');
    await scripts.restored();
    if (example?.phase === 'play') {
      const steps = example.actions.map(([keys, frames]) => ({ keys, frames }));
      const pic = $('screen').toDataURL();
      state = await session.command({ action: 'watch', path, steps });
      if (state.undo) pictures.set(state.undo.id, pic);
    }
    const proof = example ? { key: example.key, phase: example.phase, frame: example.frame,
      checked: example.checked, original: !edits.length } : undefined;
    return { ...state, example: proof, trial: trial.setup, base: save, arrived: state.scene === scene, invoked,
      parked: { scene: parked.scene, frame: parked.frame }, scripts: trial.scripts.map(e => e.id),
      courses: trial.courses?.map(c => c.id), warnings: trial.warnings };
  }
  async function finish(cmd, edits) {
    if (session.courses && (cmd.keepScripts || !cmd.discard))
      throw new Error('Export the ride or confirm discard. Course launch scripts stay in the trial.');
    const changes = session.courses ? [] : differences(parked.edits, edits);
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
        if (session.courses || cmd.action === 'try_course' && differences(parked.edits, await scripts.project()).length)
          throw new Error('Export the trial project or confirm discard before replacing it.');
        if (hasFrames(history) || mods.active)
          throw new Error('Leaving the trial discards its kept frames and live mod. Confirm before continuing.');
      }
      // The ride's launch script belongs to the course. Discarding the
      // course also discards that shortcut before any later room trial.
      const edits = session.courses ? parked.edits : await scripts.project();
      return cmd.action !== 'end_trial' ? await start(cmd, current, edits) : await finish(cmd, edits);
    } finally {
      busy = false;
    }
  }

  $('try-room').onclick = run(async () => {
    if (!await confirmExit(false, false)) return;
    await execute({ action: 'stage', scene: Number($('try-room').dataset.room),
      entrance: Number($('arrival').value), assist: $('assist').checked, save: $('trial-base').value, discard: true });
  });
  for (const [id, keep] of [['end-trial', false], ['bring-back', true]]) {
    $(id).onclick = run(async () => {
      if (!await confirmExit(true, keep)) return;
      await execute({ action: 'end_trial', keepScripts: keep, discard: true });
    });
  }
  async function loadProject(project) {
    if (project?.version !== 1 || !Array.isArray(project.courses)) throw new Error('Choose a course project');
    if (parked && !await confirmExit(true, false)) return;
    await execute({ action: 'try_course', project, discard: true });
  }
  $('ride-restart').onclick = run(async () => {
    const project = { version: 1, courses: session.courses, scripts: await scripts.project(), save: session.checkpoint };
    if ((hasFrames((await session.command({ action: 'history' })).history) || mods.active) &&
        !confirm('Restart the ride and discard its saved frames and live mod?')) return;
    await execute({ action: 'try_course', project, discard: true });
  });
  $('ride-export').onclick = run(() => execute({ action: 'export_ips', coursesOnly: true, download: true }));
  $('save-project').onclick = run(async () => {
    const edits = await scripts.project();
    if (!edits.length && !session.courses) throw new Error('Apply a script before saving');
    const data = session.courses ?
      { version: 1, courses: session.courses, scripts: edits, save: session.checkpoint } : edits;
    const a = document.createElement('a');
    a.download = session.courses ? 'boktai3-course.json' : 'boktai3-scripts.json';
    a.href = URL.createObjectURL(new Blob([JSON.stringify(data, null, 2) + '\n'], { type: 'application/json' }));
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
    if (edits?.version === 1) return loadProject(edits);
    const request = { action: 'apply_scripts', edits };
    await execute({ ...request, preview: true });
    const ids = edits.map(e => e.id);
    if (!confirm('Apply ' + ids.length + ' scripts to this session?\n\n' + ids.join(', ') +
      '\n\nOther edits will stay in place. Use the saved frame to undo.')) return;
    await execute(request);
    toast('Scripts loaded. They take effect on the next call or room trial.');
  });
  return { command, clear, restored, confirmExit, loadProject, get busy() { return busy; } };
}
