// Park one paused worker while another runs Continue on a temporary save.
// Slot edits can travel between the two. Actor memory and progress stay put.
const $ = id => document.getElementById(id);
const isProject = cmd => ['try_project', 'try_course'].includes(cmd.action);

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

// Offsets count pad reads. A change after K reads starts on read K+1.
// Keep each subsequent hold intact, including any sunlight it carries.
export function boundaries(project) {
  const result = [];
  let at = 0, solar;
  for (const [i, step] of (project?.steps || []).entries()) {
    if (i) result.push({ at, index: i, keys: step.keys || '', frames: step.frames,
      solar: step.solar ?? solar, lightChanged: step.solar != null && step.solar !== solar });
    solar = step.solar ?? solar;
    at += step.frames;
  }
  return result;
}

export function shifted(project, at, offset) {
  const boundary = boundaries(project).find(b => b.at === at);
  if (!boundary) throw new Error('Choose a boundary from the current recording');
  const steps = project.steps.slice();
  const i = boundary.index - 1;
  if (!Number.isSafeInteger(offset) || !offset || steps[i].frames + offset < 1)
    throw new Error('Leave at least one input read in the preceding hold');
  steps[i] = { ...steps[i], frames: steps[i].frames + offset };
  const move = n => n < at ? n : n + offset;
  const edited = { ...project, steps };
  if (project.ready != null) edited.ready = move(project.ready);
  if (project.chapters) edited.chapters = project.chapters.map(c => ({ ...c, at: move(c.at) }));
  return edited;
}

export function createTrials({ session, scripts, lines, mods, pictures, reset, catalog, api, execute, run, toast }) {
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
    if (!parked) return !lines.dirty || confirm('Discard the text you have not applied yet?');
    const { history } = await session.command({ action: 'history' });
    const losing = [];
    if (lines.dirty) losing.push('text you have not applied yet');
    if (hasFrames(history)) losing.push('the frames you kept in this trial');
    if (mods.active) losing.push('the running trial mod');
    if (session.hasLiveData && !session.project) losing.push("the live data changes in this trial");
    if (session.project) losing.push('the current project and trial edits');
    if (returning && !keep && !session.project && differences(parked.edits, await scripts.project()).length)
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
    const project = isProject(cmd);
    const course = project && !!cmd.project?.courses && cmd.project.startAt !== 'save';
    if (project && !course && cmd.project?.save) {
      if (!catalog().checkpoints.some(row => row.name === cmd.project.save))
        throw new Error('This project needs a local copy of save ' + cmd.project.save);
      save = cmd.project.save;
    }
    if (course) {
      const wanted = cmd.project?.save || '0071.sav';
      save = catalog().checkpoints.some(row => row.name === wanted) ? wanted :
        catalog().checkpoints.find(row => row.name === 'ShinBok2.sav')?.name || save;
    }
    const trial = project ? await api('project', { save, project: cmd.project }) : await api('stage', { ...query, edits });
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
    $('message').textContent = (project ? 'Opening the project' : 'Trying room ' + scene) +
      ' from a temporary copy of ' + save + '…';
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
      'Trial · ' + trial.setup.scene + ' · ' + (trial.setup.label || 'entrance ' + trial.setup.entrance);
    $('bring-back').hidden = project;
    $('course-tools').hidden = !project;
    const transitions = boundaries(trial.project);
    $('show-inputs').hidden = !transitions.length;
    $('show-inputs').setAttribute('aria-expanded', 'false');
    $('inputs-bar').hidden = true;
    const options = transitions.map(b => new Option('After ' + b.at + ' · ' +
      (b.keys ? b.keys.toUpperCase() : 'Wait') +
      (b.lightChanged ? ' · Light ' + (255 - b.solar) : '') + ' · ' + b.frames + ' polls', b.at));
    $('input-at').replaceChildren(...options);
    const next = transitions.find(b => b.at > (trial.project.ready || 0));
    if (next) $('input-at').value = String(next.at);
    const chapters = trial.project?.chapters || [];
    $('chapter-bar').hidden = !chapters.length;
    $('chapter').replaceChildren(...chapters.map((c, i) => new Option((i + 1) + '. ' + c.name, c.at)));
    if (project) {
      const gear = trial.project.gear;
      const story = trial.setup.story;
      $('ride-edit').hidden = !!story && !course && !gear;
      $('ride-export').hidden = !!story && !course && !gear && !trial.project.texts &&
        !trial.project.english && !trial.project.sprites && !trial.project.backdrops && !trial.project.songs && !trial.project.rewards;
      $('trial-room').textContent = course ? 'Coffin Bike · ' + trial.setup.course : 'Equipment trial · ' + save;
      $('ride-edit').textContent = course ? 'Course editor ↗' : 'Equipment in Atlas ↗';
      $('ride-edit').href = course ? '/bike?id=' + trial.setup.course : trial.project.back || '/atlas';
      $('ride-export').textContent = course ? gear ? 'Data-only IPS' : 'Course-only IPS' : 'Gear-only IPS';
      $('watch-play').hidden = $('watch-end').hidden = !state.recording;
      $('parked-info').textContent = course ? (trial.setup.staged ? 'Trial from a copy of ' + save + '. ' : '') +
        'Hold A and S for L + R, then steer with ↑ and ↓. Export just the data or include the launch scripts.' :
        'This trial uses a temporary inventory. ' + (state.recording ? 'Play the example or press a key to take control. ' : '') +
        'Gear-only IPS leaves the story and trial scripts out.';
      if (story) {
        const { texts, sprites, backdrops, songs, rewards, english } = trial.project;
        $('trial-room').textContent = (trial.project.title || 'Story') + ' · ' + save;
        $('ride-export').textContent = 'Assets only';
        const pieces = [english && 'English · ' + english, texts && texts.length + ' text entries',
          sprites && sprites.length + ' sprites', backdrops && backdrops.length + ' backdrops',
          rewards && rewards.length + (rewards.length === 1 ? ' reward' : ' rewards'),
          songs && songs.length + (songs.length === 1 ? ' song' : ' songs'),
          trial.courses?.length && trial.courses.length + (trial.courses.length === 1 ? ' course' : ' courses'),
          trial.scripts.length && trial.scripts.length + ' scripts', trial.timer && 'Cartridge timer'];
        $('parked-info').textContent = (pieces.filter(Boolean).join(' · ') || 'Original cartridge') +
          (state.recording ? '. Play the example or take over with the keyboard.' : '.');
      }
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
    return { ...state, example: proof, trial: trial.setup, base: save, arrived: project && !course ? true : state.scene === scene, invoked,
      parked: { scene: parked.scene, frame: parked.frame }, chapters, scripts: trial.scripts.map(e => e.id),
      courses: trial.courses?.map(c => c.id), gear: Object.keys(trial.project?.gear || {}), warnings: trial.warnings };
  }
  async function finish(cmd, edits) {
    if (session.hasLiveData && !cmd.discard)
      throw new Error('Export and confirm discard of the trial’s live data changes before returning');
    if (session.project && (cmd.keepScripts || !cmd.discard))
      throw new Error('Export the project or confirm discard. Launch scripts stay in the trial.');
    const changes = session.project ? [] : differences(parked.edits, edits);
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
      if (lines.dirty && !cmd.discard) throw new Error('Apply or discard text drafts before switching trials.');
      if (parked && !cmd.discard) {
        const { history } = await session.command({ action: 'history' });
        if (session.hasLiveData || session.project || isProject(cmd) && differences(parked.edits, await scripts.project()).length)
          throw new Error('Export the trial project or confirm discard before replacing it.');
        if (hasFrames(history) || mods.active)
          throw new Error('Leaving the trial discards its kept frames and live mod. Confirm before continuing.');
      }
      // Never carry a project's launch scripts into an unrelated trial.
      const edits = session.project ? parked.edits : await scripts.project();
      return cmd.action !== 'end_trial' ? await start(cmd, current, edits) : await finish(cmd, edits);
    } finally {
      busy = false;
    }
  }

  $('try-room').onclick = run(async () => {
    if (!await confirmExit(false, false)) return;
    await execute({ action: 'stage', scene: Number($('try-room').dataset.room),
      entrance: $('arrival').value === 'event' ? 'event' : Number($('arrival').value),
      assist: $('assist').checked, save: $('trial-base').value, discard: true });
  });
  for (const [id, keep] of [['end-trial', false], ['bring-back', true]]) {
    $(id).onclick = run(async () => {
      if (!await confirmExit(true, keep)) return;
      await execute({ action: 'end_trial', keepScripts: keep, discard: true });
    });
  }
  async function loadProject(project) {
    if (project?.version !== 1) throw new Error('Choose a version 1 Studio project');
    if (!await confirmExit(true, false)) return;
    await execute({ action: 'try_project', project, discard: true });
  }
  async function needsConfirmation() {
    return lines.dirty || scripts.draftCount || mods.active || hasFrames((await session.command({ action: 'history' })).history);
  }
  let shifting = false;
  async function retime({ at, offset, discard, first = 0 }) {
    if (busy || shifting) throw new Error('Wait for the current recording');
    const project = session.publication;
    if (!project?.steps) throw new Error('Open a project with recorded inputs');
    if (offset == null) {
      const rows = boundaries(project);
      if (!Number.isInteger(first) || first < 0) throw new Error('Use a nonnegative boundary index');
      return { ready: project.ready || 0, total: rows.length, first, boundaries: rows.slice(first, first + 64) };
    }
    shifting = true;
    try {
      if (!discard && await needsConfirmation())
        throw new Error('Restarting clears saved frames, drafts and live JavaScript. Confirm discard first.');
      const changed = shifted(project, at, offset);
      changed.scripts = await scripts.project();
      await execute({ action: 'try_project', project: changed, discard: true });
      showInputs(true);
      $('input-at').value = String(at + offset);
      const result = await execute({ action: 'demonstrate', fast: true });
      return { ...result, at: at + offset, offset };
    } finally {
      shifting = false;
    }
  }

  function showInputs(visible) {
    $('inputs-bar').hidden = !visible;
    $('show-inputs').setAttribute('aria-expanded', String(visible));
  }
  $('show-inputs').onclick = () => showInputs($('inputs-bar').hidden);
  for (const [id, offset] of [['input-early', -1], ['input-late', 1]]) {
    $(id).onclick = run(async () => {
      if (await needsConfirmation() && !confirm('Restart the project and discard its saved frames, drafts and live mod?')) return;
      $('input-early').disabled = $('input-late').disabled = true;
      try {
        const result = await retime({ at: Number($('input-at').value), offset, discard: true });
        toast(result.interrupted || (result.playback?.different ? 'Some inputs changed during replay.' :
          'Replayed one poll ' + (offset < 0 ? 'earlier.' : 'later.')));
      } finally {
        $('input-early').disabled = $('input-late').disabled = false;
      }
    });
  }
  async function restart() {
    const project = { ...session.publication, scripts: await scripts.project() };
    if (await needsConfirmation() &&
        !confirm('Restart the project and discard its saved frames, drafts and live mod?')) return;
    return execute({ action: 'try_project', project, discard: true });
  }
  $('ride-restart').onclick = run(restart);
  $('chapter-go').onclick = run(async () => {
    const until = Number($('chapter').value);
    $('chapter-go').disabled = true;
    try {
      const state = await session.command({ action: 'pause' });
      if (state.recording.position >= until && !await restart()) return;
      $('chapter').value = String(until);
      const result = await execute({ action: 'demonstrate', fast: true, until });
      if (result.playback?.different) toast('The game read different inputs. Retry to start again.');
      $('screen').focus({ preventScroll: true });
    } finally {
      $('chapter-go').disabled = false;
    }
  });
  $('ride-export').onclick = run(() => execute({ action: 'export_ips', dataOnly: true, download: true }));
  for (const [id, fast] of [['watch-play', false], ['watch-end', true]]) {
    $(id).onclick = run(async () => {
      const result = await execute({ action: 'demonstrate', fast });
      if (result.playback?.different) toast('The game read different inputs. Retry to start again.');
    });
  }
  $('save-project').onclick = run(async () => {
    const edits = await scripts.project();
    if (!edits.length && !session.publication) throw new Error('Apply a script before saving');
    const data = session.publication ?
      { ...session.publication, scripts: edits } : edits;
    const a = document.createElement('a');
    a.download = session.publication ? 'boktai3-project.json' : 'boktai3-scripts.json';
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
  return { command, clear, restored, confirmExit, loadProject, retime, get busy() { return busy; } };
}
