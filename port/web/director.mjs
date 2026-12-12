import { createRewind } from './rewind.mjs';
import { liveActors } from './live-actors.mjs';

// One command path for the player and the MCP client. Everything, including
// snapshot restoration, runs synchronously in the game's VBlank import.
export function createDirector({ g, ex, tools, control, send, redraw, startSave }) {
  const history = createRewind(ex);
  const actors = liveActors(g, tools);
  const paused = () => !!Atomics.load(control, 2);
  const setPause = on => Atomics.store(control, 2, on ? 1 : 0);
  let sequence = null;
  let ready = false;
  let renderFrom = 0;
  let revision = 0;

  function state() {
    return { ...g.lib.where(), paused: paused(), solar: Atomics.load(control, 3), revision };
  }
  function snapshot() {
    return { ...state(), attribution: tools.captureAttribution() };
  }
  function bookmark(name, automatic = false) {
    name = String(name || '').trim().slice(0, 60) || 'Frame ' + g.frameNo;
    return history.mark(snapshot(), name, automatic);
  }
  function restore(id) {
    const saved = history.restore(id);
    setPause(true);
    Atomics.store(control, 3, saved.solar);
    Atomics.store(control, 5, 0);
    g.keys = 0;
    g.syncFrame(saved.frame);
    tools.restoreAttribution(saved.attribution);
    actors.invalidate();
    g.refresh();
    revision++;
    redraw(saved.frame);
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
    if (cmd.action === 'step') {
      start(cmd.steps, !!cmd.fast, reply);
      return;
    }
    const result = perform(cmd);
    reply({ ...state(), ...result });
  }
  function tick(n) {
    if (renderFrom && n === renderFrom) ex.port_video_set_enabled(1);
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
    if (ready && n % 12 === 0) history.remember(snapshot());
  }
  function input(physical) {
    if (!sequence) return physical;
    const step = sequence.holds[0];
    if (!--step.frames) sequence.holds.shift();
    return step.buttons;
  }
  if (startSave) {
    const steps = [...g.lib.continueSave()];
    // Match gameapi.frame(0), which consumes the first tick of the first
    // wait before returning keys. Do not render the skipped opening menus.
    steps[0].frames--;
    renderFrom = steps.reduce((n, s) => n + s.frames, 0) - 3;
    ex.port_video_set_enabled(0);
    start(steps, true, null, true);
  } else ready = true;
  return { tick, input, command, get fast() { return !!sequence?.fast; },
    get trackActors() { return g.frameNo >= renderFrom; },
    get showFrame() { return !sequence?.fast || !sequence.holds.length; } };
}
