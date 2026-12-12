import { createRewind } from './rewind.mjs';
import { createPollLog } from './poll-log.mjs';
import { liveScripts } from './live-scripts.mjs';
import { liveMods } from './live-mods.mjs';
import { liveActors } from './live-actors.mjs';

// One command path for the player and the MCP client. Everything, including
// snapshot restoration, runs synchronously in the game's VBlank import.
export function createDirector({ g, ex, tools, control, send, redraw, startSave, runMod }) {
  const history = createRewind(ex);
  const scripts = liveScripts(g, ex.memory);
  const log = createPollLog(g, control);
  const actors = liveActors(g, tools, scripts);
  const mods = liveMods({ g, tools, actors, run: runMod });
  let entranceFrame = -1, arrivalFrame = -1;
  const paused = () => !!Atomics.load(control, 2);
  const setPause = on => Atomics.store(control, 2, on ? 1 : 0);
  let sequence = null;
  let ready = false;
  let renderFrom = 0;
  let revision = 0;

  function state() {
    return { ...g.lib.where(), paused: paused(), solar: Atomics.load(control, 3), revision, liveMod: mods.info(), jsReady: mods.ready };
  }
  function snapshot() {
    return { ...state(), polls: log.snapshot(), scripts: scripts.snapshot(), modState: mods.snapshot(), attribution: tools.captureAttribution() };
  }
  function bookmark(name, automatic = false) {
    name = String(name || '').trim().slice(0, 60) || 'Frame ' + g.frameNo;
    return history.mark(snapshot(), name, automatic);
  }
  function restore(id, replay = false) {
    const saved = replay ? history.returnToEntrance() : history.restore(id);
    scripts.restore(saved.scripts, replay);
    log.restore(saved.polls);
    if (replay) mods.restart();
    else mods.restore(saved.modState);
    if (replay) ex.port_video_set_enabled(1);
    setPause(true);
    Atomics.store(control, 3, saved.solar);
    Atomics.store(control, 5, 0);
    g.keys = 0;
    g.syncFrame(saved.frame);
    tools.restoreAttribution(saved.attribution);
    actors.invalidate();
    g.refresh();
    revision++;
    redraw(saved.frame, !replay);
    return { restored: id };
  }
  function settle(reason) {
    const current = sequence;
    sequence = null;
    if (current.boot) {
      ready = true;
      history.remember(snapshot());
      send({ type: 'arrival', state: state() });
    } else {
      if (current.replay) history.remember(snapshot());
      current.reply({ ...state(), played: g.frameNo - current.start, interrupted: reason });
    }
  }
  function start(steps, fast, reply, boot = false) {
    if (!Array.isArray(steps) || !steps.length || steps.length > 128)
      throw new Error('Use 1 to 128 input steps');
    const holds = steps.map(({ frames, keys }) => {
      if (!Number.isInteger(frames) || frames < 1) throw new Error('Each step needs a positive frame count');
      if (typeof keys !== 'string' && keys !== undefined && !boot) throw new Error('Use button names');
      const buttons = g.keyMask(keys);
      if (buttons > 1023) throw new Error('Unknown button combination');
      return { frames, buttons };
    });
    if (holds.reduce((n, h) => n + h.frames, 0) > (fast ? 3600 : 900))
      throw new Error('Use at most 900 frames at play speed or 3600 at fast speed');
    sequence = { holds, fast, reply, boot, start: g.frameNo };
    Atomics.store(control, 5, 0);
    setPause(false);
  }

  // Querying a frame does not move it. An edit validates the whole batch
  // before taking an undo point or writing the first byte.
  function perform(cmd) {
    switch (cmd.action) {
      case 'view': {
        const list = actors.list();
        return { actors: cmd.all ? list : list.filter(a => a.box || a.player), taskCount: list.length };
      }
      case 'pause': setPause(true); break;
      case 'play': setPause(false); break;
      case 'inspect': {
        const actor = actors.inspect(cmd.ref);
        const q = String(cmd.search || '').toLowerCase();
        const fields = actor.fields.filter(f => f.path.toLowerCase().includes(q));
        const first = Math.max(0, Number(cmd.first) | 0);
        return { actor: { ...actor, fields: fields.slice(first, first + 80), total: fields.length, first } };
      }
      case 'mod': return { mod: mods.info(true) };
      case 'install_mod':
      case 'remove_mod': {
        const planned = mods.plan({ ...cmd, remove: cmd.action === 'remove_mod' });
        if (cmd.preview) return { preview: true, ...planned.info };
        const undo = bookmark('Before ' + (planned.info.name || 'removing mod'), true);
        setPause(!cmd.play);
        planned.install();
        revision++;
        redraw(g.frameNo, true);
        return { undo, mod: mods.info(true) };
      }
      case 'comparison': {
        setPause(true);
        const edits = scripts.list().edits.map(({ id }) => ({ id, source: scripts.active(id).source }));
        return { tape: log.encode(), edits };
      }
      case 'scripts': return { ...scripts.list(), canReplay: history.canReplay() };
      case 'active': return { edit: scripts.active(cmd.id) };
      case 'variables': return { values: scripts.read(cmd.fields) };
      case 'history': return { history: history.list() };
      case 'mark': return { bookmark: bookmark(cmd.name) };
      case 'forget': history.forget(cmd.id); break;
      case 'restore': return restore(cmd.id);
      case 'rewind': {
        if (!Number.isInteger(cmd.frames) || cmd.frames < 1) throw new Error('Choose a positive frame count');
        const past = history.list().past.filter(r => r.frame < g.frameNo);
        if (!past.length) throw new Error('No earlier frames. Play a little first.');
        const closest = past.reverse().find(r => r.frame <= g.frameNo - cmd.frames) || past.at(-1);
        return restore(closest.id);
      }
      case 'move':
      case 'edit': {
        const plan = cmd.action === 'move' ? actors.move(cmd) : actors.prepare(cmd.changes);
        if (cmd.preview) return { preview: true, changes: plan.changes };
        const undo = bookmark(cmd.name || ('Before ' + plan.changes[0].path), true);
        plan.apply();
        revision++;
        setPause(true);
        return { undo, changes: plan.changes };
      }
      case 'sun':
        if (!Number.isInteger(cmd.level) || cmd.level < 0 || cmd.level > 255) throw new Error('Use 0 to 255 sunlight');
        Atomics.store(control, 3, 255 - cmd.level);
        break;
      default: throw new Error('Unknown game command');
    }
    return {};
  }
  function command(cmd, reply) {
    if (!ready) throw new Error('Still loading the checkpoint');
    if (sequence && cmd.action === 'pause') {
      setPause(true);
      settle('paused');
    }
    if (sequence && !['view', 'inspect', 'history'].includes(cmd.action))
      throw new Error('The game is playing an input sequence. Pause to take over.');
    if (cmd.action === 'install') {
      const install = scripts.plan(cmd.edit);
      if (cmd.entrance && !history.canReplay())
        throw new Error('A checkpoint at the main game loop is needed for an entrance replay');
      const undo = bookmark('Before script ' + cmd.edit.id, true);
      if (cmd.entrance) restore(null, true);
      install();
      revision++;
      const installed = { undo, idChanged: cmd.edit.id, active: scripts.list().edits };
      if (cmd.entrance) {
        // Replay the last quiet stretch of Continue. Prior task instances
        // have gone away. The engine allocates them from the new script.
        start([{ frames: arrivalFrame - entranceFrame }], true, state => reply({ ...state, ...installed }));
        sequence.replay = true;
        return;
      }
      setPause(true);
      reply({ ...state(), ...installed });
      return;
    }
    if (cmd.action === 'step') {
      start(cmd.steps, !!cmd.fast, reply);
      return;
    }
    const result = perform(cmd);
    reply({ ...state(), ...result });
  }
  function tick(n) {
    if (sequence?.boot && n === entranceFrame) history.keepEntrance(snapshot());
    if (n === renderFrom) ex.port_video_set_enabled(1);
    if (sequence) {
      if (!sequence.holds.length) {
        setPause(true);
        settle();
        return;
      }
      if (!sequence.boot && (paused() || Atomics.load(control, 0) || Atomics.load(control, 5))) {
        settle('player took control');
      }
    }
    if (ready && !sequence?.replay && n % 12 === 0) history.remember(snapshot());
  }
  function input(physical) {
    if (!sequence) return mods.update(physical);
    const step = sequence.holds[0];
    if (!--step.frames) sequence.holds.shift();
    return sequence.boot || sequence.replay ? step.buttons : mods.update(step.buttons);
  }
  if (startSave) {
    const steps = [...g.lib.continueSave()];
    // Match gameapi.frame(0), which consumes the first tick of the first
    // wait before returning keys. Do not render the skipped opening menus.
    steps[0].frames--;
    arrivalFrame = steps.reduce((n, s) => n + s.frames, 0);
    if (!steps.at(-1).keys && steps.at(-1).frames > 3)
      entranceFrame = arrivalFrame - steps.at(-1).frames;
    renderFrom = arrivalFrame - 3;
    ex.port_video_set_enabled(0);
    start(steps, true, null, true);
  } else ready = true;
  return { tick, input, command, draw: mods.draw, get fast() { return !!sequence?.fast; },
    get trackActors() { return ready || g.frameNo >= renderFrom; },
    get showFrame() { return !sequence?.fast || !sequence.holds.length; } };
}
