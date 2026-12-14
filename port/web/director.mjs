import { callPath, watchCall, followField } from './call-watch.mjs';
import { createRewind, createMovieFrames } from './rewind.mjs';
import { registry } from './room-events.mjs';
import { createTake } from './input-take.mjs';
import { recording } from './project-input.mjs';
import { installSolarTimer, timerStats } from './solar-timer.mjs';
import { createPollLog } from './poll-log.mjs';
import { liveScripts } from './live-scripts.mjs';
import { liveMods } from './live-mods.mjs';
import { liveActors } from './live-actors.mjs';
import { liveText } from './live-text.mjs';
import { englishMenu } from './live-english.mjs';

// One command path for the player and the MCP client. Everything, including
// snapshot restoration, runs synchronously in the game's VBlank import.
export function createDirector({ g, ex, hot, tools, control, send, redraw, startSave, runMod, initialScripts, initialWatch, free, course, project, timer }) {
  if (timer) installSolarTimer(ex, timer);
  const history = createRewind(ex);
  const scripts = liveScripts(g, ex.memory, free);
  if (project?.english) englishMenu(g);
  if (initialScripts?.length) scripts.planMany(initialScripts)();
  const log = createPollLog(g, control);
  const demo = recording(project, g.keyMask);
  const take = createTake(12600);
  const text = liveText(g, scripts, project);
  const actors = liveActors(g, tools, scripts);
  const mods = liveMods({ g, tools, actors, run: runMod });
  let entranceFrame = -1, arrivalFrame = -1;
  const paused = () => !!Atomics.load(control, 2);
  const setPause = on => Atomics.store(control, 2, on ? 1 : 0);
  let sequence = null;
  let ready = false;
  let renderFrom = 0, exposed = true;
  let skipping = false;
  let movie = null;
  let revision = 0;

  function state() {
    const recording = demo && { position: demo.position(log), length: demo.length, polls: log.length };
    if (timer) recording.timer = { ...timerStats(ex), active: !!ex.port_solar_playback(1) };
    const location = g.lib.where();
    return { ...location, pickupCount: text.pickups().length, sceneEdited: !!scripts.active(location.scene), recording, paused: paused(), solar: Atomics.load(control, 3), revision, liveMod: mods.info(), jsReady: mods.ready, code: hot?.version };
  }
  function snapshot() {
    return { ...state(), polls: log.snapshot(), controls: take.snapshot(), text: text.snapshot(), scripts: scripts.snapshot(), modState: mods.snapshot(), attribution: tools.captureAttribution() };
  }
  function bookmark(name, automatic = false, before) {
    name = String(name || '').trim().slice(0, 60) || 'Frame ' + g.frameNo;
    return history.mark(snapshot(), name, automatic, before);
  }
  function restore(id, replay = false, source = history) {
    const saved = replay && id == null ? history.returnToEntrance() : source.restore(id, replay);
    scripts.restore(saved.scripts, replay);
    text.restore(saved.text, replay);
    log.restore(saved.polls);
    take.restore(saved.controls);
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
    return { restored: id, textUpdates: text.changes(), rewardUpdates: text.rewards() };
  }
  function rewindTarget(frames) {
    if (!Number.isInteger(frames) || frames < 1) throw new Error('Choose a positive frame count');
    const past = history.list().past.filter(r => r.frame < g.frameNo);
    if (!past.length) throw new Error('No earlier frames. Play a little first.');
    return past.reverse().find(r => r.frame <= g.frameNo - frames) || past.at(-1);
  }
  // C hot reload (hot-swap.mjs). The swap bookmarks this frame, lets the old
  // code finish it, runs the new module on the same memory and restores the
  // bookmark: the new code continues from the frame the player saw. The
  // bookmark keeps the old code version, so restoring it later is the undo.
  function swapCode(cmd, reply) {
    if (!hot) throw new Error('This game session cannot swap code');
    if (typeof cmd.version !== 'string' || typeof cmd.url !== 'string') throw new Error('Missing code version');
    hot.register(cmd.version, cmd.url);
    hot.register('base', cmd.baseUrl);
    if (cmd.version === hot.version) return reply({ ...state(), unchanged: true });
    const before = hot.version;
    setPause(true);
    const undo = bookmark(String(cmd.name || 'Before C edit'), true);
    hot.begin(cmd.version, outcome => {
      restore(undo.id);
      reply(outcome.error ? { error: outcome.error } :
        { ...state(), undo, previousCode: before, swap: outcome.timings });
    });
  }
  // Restoring a frame from another code version swaps that code back first.
  function restoreAcross(id, reply) {
    const { past, marks } = history.list();
    const record = marks.find(r => r.id === id) || past.find(r => r.id === id);
    if (!hot || !record?.code || record.code === hot.version) return false;
    setPause(true);
    hot.begin(record.code, outcome => {
      if (outcome.error) {
        restore(id);
        return reply({ error: outcome.error });
      }
      const restored = restore(id);
      reply({ ...state(), ...restored, swap: outcome.timings });
    });
    return true;
  }
  function replayOptions() {
    const canReplay = history.canReplay();
    const played = g.frameNo - arrivalFrame;
    return { canReplay, repeatFrames: canReplay && !mods.info() && take.available(played) ? played : 0 };
  }
  function rewindCall(ids) {
    if (mods.info()) throw new Error('Pause live JavaScript changes before replaying a script');
    const recent = scripts.list().recent.filter(r => ids.includes(r.id));
    if (!recent.length) throw new Error('No recent call. Apply on the next call instead.');
    const call = recent.reduce((a, b) => a.frame <= b.frame ? a : b);
    const saved = history.list().past.findLast(r => r.frame < call.frame);
    if (!saved || g.frameNo - saved.frame > 3600)
      throw new Error('The call has left the rewind history. Apply on the next call instead.');
    const frames = g.frameNo - saved.frame;
    return { saved, holds: take.tail(frames), from: call.id, called: call.frame, replayFrames: frames };
  }
  function settle(reason) {
    const current = sequence;
    sequence = null;
    if (skipping) ex.port_video_set_enabled(1);
    skipping = false;
    if (current.preparing) {
      // This was a private preview. Leave the player on the frame they
      // arrived at, with their entire original rewind history intact.
      setPause(true);
      const preview = movie;
      restore(preview.start.id, false, preview);
      const failed = current.demo.result().different || (reason && reason !== 'paused');
      if (failed) movie = null;
      current.reply({ ...state(), prepared: failed ? 0 : preview.count,
                      previewBytes: preview.bytes });
      if (current.pause) for (const reply of current.pause) reply(state());
      return;
    }
    const witness = current.probe?.finish();
    const evidence = witness ? { witness, undo: current.undo } : {};
    if (current.demo) {
      evidence.playback = current.demo.result();
      if (current.undo) evidence.undo = current.undo;
    }
    if (current.boot) {
      if (current.demo) arrivalFrame = g.frameNo;
      demo?.arrive(log);
      ready = true;
      history.remember(snapshot());
      send({ type: 'arrival', state: { ...state(), ...evidence } });
    } else {
      if (current.replay || (current.demo && !reason) || witness) history.remember(snapshot());
      if (current.pause) for (const reply of current.pause) reply(state());
      current.reply({ ...state(), ...evidence, played: g.frameNo - current.start, interrupted: reason });
    }
  }
  function holdsFor(steps, fast, boot = false) {
    if (!Array.isArray(steps) || !steps.length || steps.length > 128)
      throw new Error('Use 1 to 128 input steps');
    const holds = steps.map(({ frames, keys, solar }) => {
      if (!Number.isInteger(frames) || frames < 1) throw new Error('Each step needs a positive frame count');
      if (typeof keys !== 'string' && keys !== undefined && !boot) throw new Error('Use button names');
      const buttons = g.keyMask(keys);
      if (buttons > 1023) throw new Error('Unknown button combination');
      if (solar !== undefined && (!Number.isInteger(solar) || solar < 0 || solar > 255))
        throw new Error('Use a raw solar level between 0 and 255');
      return { frames, buttons, solar };
    });
    if (holds.reduce((n, h) => n + h.frames, 0) > (fast ? 3600 : 900))
      throw new Error('Use at most 900 frames at play speed or 3600 at fast speed');
    return holds;
  }
  function begin(holds, fast, reply, boot = false) {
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
      case 'lines': return { reads: text.reads(), textUpdates: text.changes() };
      case 'pickup_flags': {
        const base = g.u32(0x02000708);
        if (base < 0x02000000 || base > 0x0203fc00) throw new Error('Wait for a running scene');
        const bytes = new Uint8Array(ex.memory.buffer, base, 1024);
        return { revision, pickups: text.pickups(), variables: Array.from(bytes, b => b.toString(16).padStart(2, '0')).join('') };
      }
      case 'room_edits':
        return { edits: scripts.changes(), pickups: text.pickups(), registry: registry(g), ...replayOptions() };
      case 'room_evidence': {
        if (!Array.isArray(cmd.sites) || cmd.sites.length > 4096) throw new Error('Invalid placement list');
        const tasks = actors.list().filter(a => a.origin);
        const evidence = cmd.sites.map(address => {
          const record = scripts.visit(address);
          if (!record || record.frame == null) return null;
          const created = tasks.filter(a => a.origin.sites.includes(record.payload))
            .map(a => ({ name: a.name, ref: a.ref, frame: a.origin.frame, position: a.position }));
          return { ...record, created };
        });
        return { evidence, origin: g.lib.project(0, 0, 0),
          palette: Array.from({ length: 256 }, (_, i) => g.u16(0x05000000 + 2 * i)) };
      }
      case 'mod': return { mod: mods.info(true) };
      case 'install_mod':
      case 'remove_mod': {
        const planned = mods.plan({ ...cmd, remove: cmd.action === 'remove_mod' });
        if (cmd.preview) return { preview: true, ...planned.info };
        const undo = bookmark('Before ' + (planned.info.name || 'removing mod'), true);
        setPause(!cmd.play);
        planned.install();
        take.invalidate('A live mod was installed');
        revision++;
        redraw(g.frameNo, true);
        return { undo, mod: mods.info(true) };
      }
      case 'comparison': {
        setPause(true);
        const edits = scripts.list().edits.map(({ id }) => ({ id, source: scripts.active(id).source }));
        let equipmentSample;
        if (project?.gear) {
          const base = g.u32(0x02000710);
          if (base >= 0x0203c400 && base + 0x4c0 <= 0x02040000)
            equipmentSample = Array.from(new Uint8Array(ex.memory.buffer, base + 0x1c0, 48 * 16),
              b => b.toString(16).padStart(2, '0')).join('');
        }
        return { tape: log.encode(), edits, equipmentSample };
      }
      case 'scripts': return { pickups: text.pickups(), ...scripts.list(), ...replayOptions() };
      case 'active': return { edit: scripts.active(cmd.id) };
      case 'variables': return { values: scripts.read(cmd.fields) };
      case 'history': return { history: history.list() };
      case 'mark': return { bookmark: bookmark(cmd.name) };
      case 'forget': history.forget(cmd.id); break;
      case 'restore': return restore(cmd.id);
      case 'rewind': return restore(rewindTarget(cmd.frames).id);
      case 'move':
      case 'edit': {
        const plan = cmd.action === 'move' ? actors.move(cmd) : actors.prepare(cmd.changes);
        if (cmd.preview) return { preview: true, changes: plan.changes };
        const undo = bookmark(cmd.name || ('Before ' + plan.changes[0].path), true);
        plan.apply();
        take.invalidate('This take has direct actor edits');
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
      // A skipped surface cannot become a saved frame. Wait for the next
      // draw (one tick) instead of exposing an old picture with new state.
      if (skipping) {
        (sequence.pause ??= []).push(reply);
        return;
      }
      if (sequence.fast) redraw(g.frameNo, true);
      setPause(true);
      settle('paused');
    }
    if (sequence && !['view', 'inspect', 'history'].includes(cmd.action))
      throw new Error('The game is playing an input sequence. Pause to take over.');
    if (cmd.action === 'prepare_movie') {
      if (!demo?.power || !paused() || g.frameNo !== arrivalFrame || mods.info() || revision)
        throw new Error('Open a fresh power-on recording to prepare a movie');
      const player = demo.start(log);
      movie = createMovieFrames(ex, demo.position(log), snapshot());
      begin([], true, reply);
      Object.assign(sequence, { demo: player, preparing: true });
      return;
    }
    if (cmd.action === 'leave_movie') {
      const preview = movie;
      movie = null;
      if (cmd.until == null) return reply(state());
      if (!preview || !Number.isInteger(cmd.until) || cmd.until > demo.length)
        throw new Error('Open the movie again to take control');
      const key = preview.nearest(cmd.until);
      if (key !== preview.start) restore(key.id, false, preview);
      const skip = cmd.until - key.at;
      if (!skip) return reply({ ...state(), replayed: 0 });
      const player = demo.start(log, cmd.until);
      begin([], true, result => reply({ ...result, replayed: skip }));
      sequence.demo = player;
      return;
    }
    if (movie && !sequence && !['pause', 'view', 'inspect', 'history'].includes(cmd.action))
      movie = null;
    if (cmd.action === 'pickup') {
      if (cmd.revision !== revision) throw new Error('The game changed. Read the reward again.');
      const install = text.planRewards(cmd.item);
      const replay = cmd.call ? rewindCall([cmd.from]) : null;
      const plan = { table: cmd.item.id, from: replay?.from, replayFrames: replay?.replayFrames || 0 };
      if (cmd.preview) return reply({ ...plan, preview: true });
      const undo = bookmark('Before reward ' + cmd.item.id, true, replay?.saved.id);
      if (replay) restore(replay.saved.id, true);
      const address = install();
      revision++;
      const result = { ...plan, undo, address, rewardUpdates: text.rewards() };
      if (replay) {
        begin(replay.holds, true, state => reply({ ...state, ...result }));
        sequence.replay = true;
      } else {
        setPause(true);
        reply({ ...state(), ...result });
      }
      return;
    }
    if (cmd.action === 'word') {
      const install = text.plan(cmd.item);
      const read = text.read(cmd.item.id);
      let rewind, repeat;
      if (cmd.when === 'here') {
        if (mods.info()) throw new Error('Pause live JavaScript changes before replaying a line');
        if (!read) throw new Error('The game has not requested this line. Apply for the next lookup.');
        rewind = history.list().past.findLast(r => r.frame < read.first);
        if (!rewind || rewind.frame < arrivalFrame || g.frameNo - rewind.frame > 3600)
          throw new Error('That lookup has left the rewind history. Apply for the next lookup.');
        repeat = take.tail(g.frameNo - rewind.frame);
      }
      const result = { line: cmd.item.id, replayFrames: rewind ? g.frameNo - rewind.frame : 0 };
      if (cmd.preview) return reply({ ...state(), ...result, preview: true });
      result.undo = bookmark('Before text ' + cmd.item.id, true);
      if (rewind) restore(rewind.id, true);
      result.address = install();
      result.textUpdates = text.changes();
      revision++;
      if (rewind) {
        begin(repeat, true, state => reply({ ...state, ...result }));
        sequence.replay = true;
      } else {
        setPause(true);
        reply({ ...state(), ...result });
      }
      return;
    }
    if (cmd.action === 'seek_call') {
      const replay = rewindCall([cmd.from]);
      // The lookup happens inside a frame. Stop on the next VBlank so
      // that the commands at tick zero have actually run.
      const frames = replay.called - replay.saved.frame + cmd.tick + 1;
      if (!Number.isInteger(cmd.tick) || cmd.tick < 0 || frames > 3600)
        throw new Error('Choose a tick within one minute of the call');
      const holds = take.until(replay.replayFrames, frames);
      const undo = bookmark('Before seeking to tick ' + cmd.tick, true, replay.saved.id);
      restore(replay.saved.id, true);
      begin(holds, true, state => reply({ ...state, undo, from: cmd.from, tick: cmd.tick }));
      sequence.replay = true;
      return;
    }
    if (cmd.action === 'install') {
      const edits = cmd.edits || [cmd.edit];
      const install = scripts.planMany(edits);
      const replay = cmd.call ? rewindCall(cmd.from == null ? edits.map(e => e.id) : [cmd.from]) : null;
      if (cmd.preview) return reply({ from: replay?.from, replayFrames: replay?.replayFrames });
      if (cmd.entrance && !history.canReplay())
        throw new Error('A checkpoint at the main game loop is needed for an entrance replay');
      if (cmd.repeat && (!cmd.entrance || !replayOptions().repeatFrames))
        throw new Error('No complete unmodified recording. Choose Replay entrance instead.');
      const repeat = cmd.repeat ? take.replay(g.frameNo - arrivalFrame) : [];
      const undo = bookmark(edits.length === 1 ? 'Before script ' + edits[0].id : 'Before ' + edits.length + ' edits', true, replay?.saved.id);
      if (replay) restore(replay.saved.id, true);
      else if (cmd.entrance) restore(null, true);
      install();
      revision++;
      const installed = { undo, idChanged: edits.length === 1 ? edits[0].id : undefined, changedIds: edits.map(e => e.id), active: scripts.list().edits };
      if (replay) {
        const { from, replayFrames } = replay;
        begin(replay.holds, true, state => reply({ ...state, ...installed, from, replayFrames }));
        sequence.replay = true;
        return;
      }
      if (cmd.entrance) {
        // Replay the last quiet stretch of Continue. Prior task instances
        // have gone away. The engine allocates them from the new script.
        begin([{ frames: arrivalFrame - entranceFrame, buttons: 0 }, ...repeat], true,
          state => reply({ ...state, ...installed }));
        sequence.replay = true;
        return;
      }
      setPause(true);
      reply({ ...state(), ...installed });
      return;
    }
    if (cmd.action === 'demonstrate') {
      if (!demo) throw new Error('Open a project with an example recording first');
      const player = demo.start(log, cmd.until);
      const undo = bookmark('Before playing the example', true);
      begin([], !!cmd.fast, reply);
      Object.assign(sequence, { demo: player, undo });
      return;
    }
    if (cmd.action === 'watch' || cmd.action === 'follow') {
      const steps = cmd.steps || [{ frames: 180 }];
      const holds = holdsFor(steps, true);
      const end = g.frameNo + holds.reduce((sum, h) => sum + h.frames, 0);
      const at = cmd.at ?? g.frameNo;
      if (!Number.isInteger(at) || at < g.frameNo || at >= end)
        throw new Error('Begin watching inside the requested input sequence');
      const target = cmd.action === 'follow' ? actors.target(cmd.ref, cmd.field) : null;
      if (target && (at !== g.frameNo || !ex.port_hook_sample))
        throw new Error('Follow from the current frame with a fresh port build');
      const path = target ? null : callPath(g, cmd.path || [cmd.name]);
      const undo = bookmark('Before tracing ' + (target?.path || path.at(-1).name), true);
      const arm = () => target ? followField(g, ex, target) : watchCall(g, ex, path, scripts.context);
      const probe = at === g.frameNo ? arm() : null;
      begin(holds, true, reply);
      Object.assign(sequence, { undo, probe, arm, at });
      return;
    }
    if (cmd.action === 'step') {
      begin(holdsFor(cmd.steps, !!cmd.fast), !!cmd.fast, reply);
      return;
    }
    if (cmd.action === 'hot') return swapCode(cmd, reply);
    if ((cmd.action === 'restore' || cmd.action === 'rewind') &&
        restoreAcross(cmd.action === 'restore' ? cmd.id : rewindTarget(cmd.frames).id, reply)) return;
    const result = perform(cmd);
    reply({ ...state(), ...result });
  }
  function tick(n) {
    if (sequence?.boot && n === entranceFrame) history.keepEntrance(snapshot());
    if (n === renderFrom) ex.port_video_set_enabled(1);
    if (sequence) {
      if (sequence.probe) sequence.probe.tick?.();
      else if (sequence.arm && n === sequence.at) sequence.probe = sequence.arm();
      const playback = sequence.demo;
      // In a project the first scene may already be on screen at the
      // ready point. Keep a few seconds before it, including calibration, Continue and the early room setup.
      if (playback && sequence.boot && playback.remaining <= 540 && !exposed) {
        ex.port_video_set_enabled(1);
        exposed = true;
      }
      if (playback && n - sequence.start > 12600) {
        setPause(true);
        settle('The game stopped polling for input');
        return;
      }
      const finished = playback ? playback.check() : !sequence.holds.length;
      if (sequence.pause && !finished) {
        setPause(true);
        settle('paused');
        return;
      }
      if (finished || (!sequence.boot && sequence.probe?.done)) {
        setPause(true);
        settle();
        return;
      }
      if (!sequence.boot && (paused() || Atomics.load(control, 0) || Atomics.load(control, 5))) {
        settle('player took control');
      }
    }
    if (sequence?.preparing) {
      if (n % 12 === 0) movie.sample(demo.position(log), snapshot);
      return;
    }
    if ((ready || (sequence?.boot && demo?.power && exposed)) && !sequence?.replay && !sequence?.probe && n % 12 === 0) history.remember(snapshot());
  }
  function input(physical) {
    // The worker consumes the latched edge after tick(), during the VBlank
    // wait. A press and release inside that wait must beat a recorded input.
    if (physical && sequence && !sequence.boot) settle('player took control');
    const step = sequence?.holds[0];
    if (step && !--step.frames) sequence.holds.shift();
    const buttons = sequence?.demo?.input() ?? step?.buttons ?? physical;
    if (sequence?.fast && sequence.demo && !sequence.boot) {
      // The framebuffer is output only. Still simulate every game tick,
      // including sound and interrupts. Draw every rewind sample, and allow
      // the last few frames to settle before a handoff or manual pause.
      skipping = !sequence.pause && (g.frameNo + 1) % 12 !== 0 && sequence.demo.remaining > 4;
      ex.port_video_set_enabled(skipping ? 0 : 1);
    }
    const mask = sequence?.boot || sequence?.replay ? buttons : mods.update(buttons);
    if (startSave && (demo?.power ? exposed : ready && g.frameNo >= arrivalFrame)) {
      if (mods.info()) take.invalidate('A live mod was running');
      take.append(mask, Atomics.load(control, 3));
    }
    return mask;
  }
  if (startSave && demo?.power) {
    // A power-on recording includes its own Continue sequence. Its ready
    // point is measured in input polls, independent of blank video frames.
    renderFrom = Number.MAX_SAFE_INTEGER;
    exposed = false;
    ex.port_video_set_enabled(0);
    begin([], true, null, true);
    sequence.demo = demo.start(log, demo.ready);
  } else if (startSave) {
    const steps = [...g.lib.continueSave()];
    // A race can already be in motion by the normal arrival frame.
    // Pause just before steering starts and keep the entrance replay.
    if (course) steps.at(-1).frames = 80;
    // Match gameapi.frame(0), which consumes the first tick of the first
    // wait before returning keys. Do not render the skipped opening menus.
    steps[0].frames--;
    arrivalFrame = steps.reduce((n, s) => n + s.frames, 0);
    if (!steps.at(-1).keys && steps.at(-1).frames > 3)
      entranceFrame = arrivalFrame - steps.at(-1).frames;
    renderFrom = arrivalFrame - 3;
    ex.port_video_set_enabled(0);
    begin(holdsFor(steps, true, true), true, null, true);
    if (initialWatch) {
      const path = callPath(g, initialWatch);
      sequence.at = entranceFrame;
      sequence.arm = () => watchCall(g, ex, path, scripts.context);
    }
  } else ready = true;
  function solarLevel() {
    const replay = sequence?.demo?.solar() ?? sequence?.holds[0]?.solar;
    if (replay != null) Atomics.store(control, 3, replay);
    return Atomics.load(control, 3);
  }
  function sensorInput(physical) {
    const level = solarLevel();
    // The handler applies changes at the recorded interrupt, which can
    // precede or follow the next VBlank. Keyboard control ends playback.
    const recorded = !physical && (sequence?.demo || sequence?.replay);
    return timer && ex.port_solar_playback(recorded ? 1 : 0) ? null : level;
  }
  return { tick, input, command, solarLevel, sensorInput, draw: mods.draw, get fast() { return !!sequence?.fast; },
    get trackActors() { return ready || g.frameNo >= renderFrom || demo?.power && exposed; },
    get showFrame() {
      if (sequence?.preparing) return false;
      return !sequence?.fast || sequence.pause || (sequence.demo ? sequence.demo.done :
        !sequence.holds.length || !!sequence.probe?.done && !sequence.boot);
    } };
}
