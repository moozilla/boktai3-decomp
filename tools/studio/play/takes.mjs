// Build a Studio recording from what the game read, including Continue.
// The source is a comparison sample, never a browser's key-event stream.
import { boundaries, shifted } from './trials.mjs';

const buttons = ['a', 'b', 'select', 'start', 'right', 'left', 'up', 'down', 'r', 'l'];
// port/web/poll-log.mjs and compare.py ROW. No RAM or battery bytes leave this module.
const row = 40;

export function readTake(bytes) {
  const polls = bytes.byteLength / row;
  if (!Number.isInteger(polls) || polls < 2 || polls > 10800) throw new Error('Record at least two inputs and at most three minutes.');
  const data = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  const steps = [], events = [];
  let lastButtons, lastLight, previous;
  for (let at = 1; at <= polls; at++) {
    const start = (at - 1) * row;
    const pad = data.getUint16(start, true), light = data.getUint8(start + 2);
    if (pad >= 1024) throw new Error('Invalid buttons');
    if (pad === lastButtons && light === lastLight) steps.at(-1).frames++;
    else {
      const step = { frames: 1 };
      if (pad) step.keys = buttons.filter((_, i) => pad & 1 << i).join('+');
      if (light !== lastLight) step.solar = light;
      steps.push(step);
      lastButtons = pad;
      lastLight = light;
    }
    const scene = data.getUint32(start + 4, true);
    // poll-log.mjs writes zeros for every player field when no player exists
    // (a bike race, a menu, a cutscene). That is not a life change.
    const absent = [10, 12, 14, 16].every(offset => !data.getUint16(start + offset, true));
    const life = absent ? null : data.getUint16(start + 16, true);
    if (previous?.scene !== scene && scene) events.push({ at, scene });
    if (previous?.scene === scene && scene && previous.life && life != null && life !== previous.life)
      events.push({ at, scene, before: previous.life, after: life });
    previous = { scene, life };
  }
  if (steps.length > 4096) throw new Error('Too many input changes. Rewind to an earlier point.');
  return { polls, steps, events, last: previous };
}

export function recordedProject(recording, save, publication, edits) {
  const { steps, polls, last } = recording;
  if (!save) throw new Error('Start from a checkpoint to replay your inputs.');
  // The user can take over in the middle of a story. The published future
  // and its old chapter offsets must not replace their actual button presses.
  const project = { ...publication, version: 1, save, stepsFrom: 'power-on', steps,
    title: 'My play · Scene ' + last.scene, ready: Math.max(1, polls - 180), scripts: edits };
  delete project.chapters;
  delete project.edits;
  return project;
}

export function retryPlan(project, { at, offset, until }) {
  if ((at == null) !== (offset == null)) throw new Error('Choose the input boundary and a nonzero offset together.');
  const result = at == null ? { ...project } : shifted(project, at, offset);
  const total = result.steps.reduce((s, step) => s + step.frames, 0);
  if (total > 10800) throw new Error('The shifted recording exceeds three minutes.');
  const stop = until ?? total;
  if (!Number.isSafeInteger(stop) || stop < 1 || stop > total || total < 2)
    throw new Error('Choose a point inside the new recording.');
  // Do not skip the changed input even when it precedes the default lead-in.
  result.ready = Math.max(1, Math.min(result.ready, stop, (at == null ? total : at + offset) - 1));
  return { project: result, stop, total };
}

function recent(project) {
  return boundaries(project).map(({ at, keys, solar, lightChanged }) =>
    ({ at, keys, ...(lightChanged ? { solar } : {}) }));
}

export function createTakes({ session, execute, run, toast, paired }) {
  const el = id => document.getElementById(id);
  const dialog = el('take');
  let current;
  async function capture() {
    if (!session.ready) throw new Error('Choose a checkpoint first.');
    if (!session.paused) await execute({ action: 'pause' });
    const { tape, edits, frame, revision } = await session.command({ action: 'comparison' });
    const recording = readTake(Uint8Array.from(atob(tape), c => c.charCodeAt(0)));
    if (session.setup && !session.project)
      throw new Error('A staged room needs its own starting state. Open a checkpoint or a saved project.');
    const project = recordedProject(recording, session.checkpoint, session.publication, edits);
    // Detect rewinds, script edits and other takes ending at the same frame.
    const data = new TextEncoder().encode(JSON.stringify([frame, revision, project, tape]));
    const digest = new Uint8Array(await crypto.subtle.digest('SHA-256', data));
    const id = Array.from(digest.slice(0, 12), b => b.toString(16).padStart(2, '0')).join('');
    const points = recent(project);
    const { polls, events, last } = recording;
    return { id, frame, polls, events, last, points, project, parked: session.parked };
  }

  async function command(cmd) {
    const retry = cmd.action === 'try_take';
    if (retry && (session.parked || !session.paused))
      throw new Error('Retry from a paused checkpoint. A second trial would replace the first.');
    const take = await capture();
    const { id, frame, polls, events, last, points, project, parked } = take;
    if (!retry) {
      const first = cmd.first ?? Math.max(0, points.length - 32);
      if (!Number.isSafeInteger(first) || first < 0) throw new Error('Choose a nonnegative boundary index.');
      return { id, frame, polls, last, total: points.length, first, boundaries: points.slice(first, first + 32),
        events: events.slice(-32), canRetry: !parked, ...(cmd.project ? { project } : {}) };
    }
    if (!session.paused || session.parked || session.frame !== frame || id !== cmd.id) throw new Error('The play has changed. Read it again.');
    const plan = retryPlan(project, cmd);
    const opened = await execute({ action: 'try_project', project: plan.project });
    const result = plan.stop === plan.project.ready ? opened :
      await execute({ action: 'demonstrate', until: plan.stop, fast: true });
    return { ...result, original: { id, polls, ...last }, total: plan.total, requested: plan.stop };
  }
  function update() {
    const { points, parked } = current;
    const index = Number(el('take-input').value);
    const boundary = points[index];
    const previous = points[index - 1]?.at || 0;
    el('take-earlier').disabled = parked || !boundary || boundary.at - previous < 2;
    el('take-later').disabled = parked || !boundary || current.polls === 10800;
    el('take-here').disabled = parked || !boundary;
    el('take-copy').hidden = !paired();
    el('take-change').textContent = boundary ?
      'Previous hold · ' + (current.project.steps[index].keys || 'Wait').toUpperCase() +
      ' for ' + (boundary.at - previous) + ' reads' : 'No input changes on this take.';
  }

  el('read-take').onclick = run(async () => {
    current = await capture();
    const { events, frame, polls, points, last, project, parked } = current;
    el('take-count').textContent = polls.toLocaleString() + ' input reads · Frame ' + frame;
    el('take-shot').getContext('2d').drawImage(el('screen'), 0, 0);
    el('take-life').textContent = 'Scene ' + last.scene + ' · ' + (last.life == null ? 'no player' : last.life + ' life');
    const changes = events.filter(e => e.before !== undefined);
    const loss = changes.findLast(e => e.scene === last.scene && e.before > e.after);
    el('take-event').textContent = loss ?
      'Life fell from ' + loss.before + ' to ' + loss.after + ' at read ' + loss.at + '.' :
      'The buttons and light level come from the game’s own input routine.';
    el('take-input').replaceChildren(...points.map((p, i) => {
      const previous = project.steps[i].keys;
      const move = p.keys ? p.keys.toUpperCase() : previous ? 'Release ' + previous.toUpperCase() : 'Wait';
      return new Option('After ' + p.at + ' · ' + move +
        (p.solar == null ? '' : ' · Light ' + (255 - p.solar)), i);
    }));
    // A release just before losing life is often where the player needs a second try.
    const selected = points.findLastIndex(p => p.at < (loss?.at ?? polls));
    el('take-input').selectedIndex = selected < 0 ? points.length - 1 : selected;
    el('take-input').disabled = !points.length;
    el('take-return').textContent = parked ?
      'You’re already trying a project. Save this play and open the file to work on its timing.' :
      'Earlier and later shift the change by one button read. Studio keeps this game paused while the new version plays.';
    el('take-copy').textContent = 'Copy for agent';
    el('take-note').textContent = 'The file needs this checkout’s ' + project.save +
      '. It includes inputs and applied project edits. Live memory changes and JavaScript stay here. Check the replay in mGBA.';
    update();
    if (!dialog.open) dialog.showModal();
  });
  el('take-input').onchange = () => {
    update();
    el('take-copy').textContent = 'Copy for agent';
  };
  el('take-copy').onclick = run(async () => {
    if (!current) return;
    const take = current;
    const selected = take.points[Number(el('take-input').value)];
    const note = 'I paused at frame ' + take.frame + ' in the paired Studio tab. Read studio_take and check id ' +
      take.id + '. ' + (selected ? 'Look at the input after read ' + selected.at + '. ' : '') +
      (take.parked ? 'Keep this trial open. ' : 'Use studio_try_take to try changes with my current game parked. ');
    await navigator.clipboard.writeText(note);
    if (take === current) el('take-copy').textContent = 'Copied';
  });
  el('take-save').onclick = () => {
    if (!current) return;
    const a = document.createElement('a');
    a.download = 'scene-' + current.last.scene + '-take.json';
    a.href = URL.createObjectURL(new Blob([JSON.stringify(current.project, null, 2) + '\n'], { type: 'application/json' }));
    a.click();
    setTimeout(() => URL.revokeObjectURL(a.href), 5000);
  };
  for (const [name, offset] of [['take-earlier', -1], ['take-later', 1], ['take-here', 0]]) {
    el(name).onclick = run(async () => {
      const take = current;
      const { at } = take.points[Number(el('take-input').value)];
      dialog.close();
      const result = await execute({ action: 'try_take', id: take.id, ...(offset ? { at, offset } : { until: at }) });
      if (result.playback?.different) toast('The game read different buttons. Check in mGBA.', true);
      else if (!offset) toast('Paused before that input. Use the keyboard to take over.');
      else if (take.last.life == null) toast('Replayed with the changed input. Scene ' + result.scene + ' at the end.');
      else toast('Life at the end · ' + take.last.life + ' originally, ' + result.life + ' this time');
    });
  }
  function reset() {
    if (dialog.open) dialog.close();
    current = null;
  }
  dialog.onclose = () => { if (!dialog.open) current = null; };
  return { command, reset };
}
