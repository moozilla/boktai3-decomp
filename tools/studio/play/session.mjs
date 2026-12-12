// Browser end of the existing port worker. Commands go through a single
// bounded mailbox. The sender waits for the previous command to be consumed,
// never blocks a person from interrupting a long input sequence.
export function createSession({ canvas, onState, onError, onReturn }) {
  const ctx = canvas.getContext('2d', { alpha: false });
  const image = ctx.createImageData(240, 160);
  let game = null, original = null, assets = null, number = 0;
  let audio = null, gain = null, sound = false;

  async function bytes(asset) {
    const r = await fetch('/play/' + asset);
    if (!r.ok) throw new Error('Could not load ' + asset);
    return r.arrayBuffer();
  }
  async function enableSound(on) {
    sound = on;
    if (sound && !audio) {
      audio = new AudioContext();
      gain = audio.createGain();
      gain.connect(audio.destination);
      await audio.audioWorklet.addModule('/play/audio.js');
      if (game) attachAudio(game);
    }
    if (gain) gain.gain.value = sound ? 0.6 : 0;
    if (sound) await audio.resume();
  }
  function attachAudio(s) {
    if (!gain) return;
    s.node = new AudioWorkletNode(audio, 'game-audio', { outputChannelCount: [2] });
    s.node.port.postMessage(s.audioBuffer);
    s.node.connect(gain);
  }
  function dispose(prev, message = 'Checkpoint changed') {
    if (!prev) return;
    clearTimeout(prev.timer);
    prev.worker?.terminate();
    prev.node?.disconnect();
    prev.fail(new Error(message));
    for (const w of prev.waiting.values()) w.reject(new Error(message));
    prev.waiting.clear();
  }

  function close(message) {
    dispose(game, message);
    dispose(original, message);
    game = original = null;
  }
  function resume(prev) {
    game = prev;
    ctx.putImageData(prev.picture, 0, 0);
    prev.picture = null;
    if (prev.node) prev.node.connect(gain);
    else attachAudio(prev);
    Atomics.store(prev.control, 0, 0);
    Atomics.store(prev.control, 5, 0);
  }
  function leaveTrial() {
    if (!original) throw new Error('There is no parked game');
    dispose(game);
    resume(original);
    original = null;
  }

  function boot(save, mods = false, trial = null) {
    if (trial && (!game?.ready || !Atomics.load(game.control, 2) || game.waiting.size))
      throw new Error('Pause the game and finish any active commands first');
    const previous = trial && game;
    if (previous) {
      previous.picture = ctx.getImageData(0, 0, 240, 160);
      previous.node?.disconnect();
    } else close();
    return new Promise((done, fail) => {
      if (!crossOriginIsolated) return fail(new Error('Use the local Studio server on localhost or 127.0.0.1'));
      const mailbox = new SharedArrayBuffer(8 + 262144);
      const s = game = {
        control: new Int32Array(new SharedArrayBuffer(32)),
        header: new Int32Array(mailbox, 0, 2), data: new Uint8Array(mailbox, 8),
        waiting: new Map(), queue: [], ready: false, frame: 0, fail, save, setup: trial?.setup, project: trial?.project,
        audioBuffer: new SharedArrayBuffer(16 + 8 * 16384),
      };
      Atomics.store(s.control, 3, 232);
      const error = text => {
        if (game !== s) return;
        dispose(s, text);
        game = null;
        if (previous && !s.ready) resume(previous);
        else if (original) {
          leaveTrial();
          onReturn?.();
          sendCommand(game, { action: 'view' }).catch(onError);
        }
        onError(text);
      };
      s.timer = setTimeout(() => error('The room did not finish loading'), trial ? 15000 : 60000);
      assets ||= Promise.all([bytes('game.wasm'), bytes('rom.gba')]).catch(e => { assets = null; throw e; });
      const battery = trial ? Uint8Array.from(atob(trial.battery), c => c.charCodeAt(0)).buffer :
        save ? bytes('save/' + encodeURIComponent(save)) : null;
      Promise.all([assets, battery]).then(([[wasm, rom], data]) => {
        if (game !== s) return;
        const worker = s.worker = new Worker('/play/worker.js', { type: 'module' });
        const arrival = state => {
          clearTimeout(s.timer);
          if (previous) {
            // Park exactly one game. A second trial is validated before we
            // release the first trial, even when the new room fails to boot.
            if (original) dispose(previous);
            else original = previous;
          }
          s.ready = true;
          s.arrivalFrame = state.frame;
          if (!trial) onState(state);
          done(state);
        };
        worker.onerror = e => error(e.message || 'The game worker stopped');
        worker.onmessage = ({ data: m }) => {
          if (s !== game && (s !== original || m.type !== 'reply')) return;
          if (m.type === 'frame') {
            image.data.set(new Uint8ClampedArray(m.pixels));
            ctx.putImageData(image, 0, 0);
            s.frame = m.n;
            if (!save && !s.ready) arrival({ frame: m.n, paused: false });
          } else if (m.type === 'reply') {
            const w = s.waiting.get(m.id);
            if (!w) return;
            s.waiting.delete(m.id);
            if (m.error) w.reject(new Error(m.error.split('\n')[0].replace(/^Error: /, '')));
            else {
              const { type, id, ...state } = m;
              if (state.rewardUpdates) {
                s.rewards = state.rewardUpdates;
                delete state.rewardUpdates;
              }
              if (state.textUpdates) {
                const { textUpdates } = state;
                s.lines = textUpdates;
                delete state.textUpdates;
              }
              if (s === game) onState(state);
              w.resolve(state);
            }
          } else if (m.type === 'arrival') arrival(m.state);
          else if (m.type === 'fatal') error(m.text);
        };
        attachAudio(s);
        // The only provider of these ranges is the local typed Studio
        // compilers. Keep the original cartridge buffer for ordinary starts.
        const cartridge = trial?.patches?.length ? rom.slice(0) : rom;
        for (const patch of trial?.patches || []) {
          const bytes = Uint8Array.from(atob(patch.data), c => c.charCodeAt(0));
          new Uint8Array(cartridge, patch.address - 0x08000000, bytes.length).set(bytes);
        }
        worker.postMessage({ wasm, rom: cartridge, save: data, live: true, mods, scripts: trial?.scripts,
          watch: trial?.watch, timer: trial?.timer, free: trial?.free, course: trial?.setup?.course, project: trial?.project,
          controlBuffer: s.control.buffer, mailboxBuffer: mailbox, audioBuffer: s.audioBuffer });
      }).catch(e => error(e.message));
    });
  }

  function pump(s) {
    if ((s !== game && s !== original) || !s.queue.length) return;
    if (Atomics.load(s.header, 0)) {
      setTimeout(() => pump(s), 4);
      return;
    }
    const data = s.queue.shift();
    s.data.set(data);
    Atomics.store(s.header, 1, data.length);
    Atomics.store(s.header, 0, 1);
    if (Atomics.load(s.control, 2)) Atomics.notify(s.control, 4);
    if (s.queue.length) setTimeout(() => pump(s), 4);
  }

  async function sendCommand(s, cmd) {
    if (!s?.ready) throw new Error('Open a checkpoint first');
    if (s.waiting.size >= 32) throw new Error('Too many queued actions');
    const id = ++number;
    const data = new TextEncoder().encode(JSON.stringify({ id, op: 'live', command: cmd }));
    if (data.length > s.data.length) throw new Error('Command is too big for the game mailbox');
    return new Promise((resolve, reject) => {
      s.waiting.set(id, { resolve, reject });
      s.queue.push(data);
      if (s.queue.length === 1) pump(s);
    });
  }

  function input(keys) {
    const c = game?.control;
    if (!c || !game.ready) return;
    const before = Atomics.exchange(c, 0, keys);
    if (keys) Atomics.or(c, 5, keys & ~before);
  }
  return { command: cmd => sendCommand(game, cmd), input, boot, close, leaveTrial, enableSound,
    parkedCommand(cmd) {
      if (!original || !['scripts', 'install'].includes(cmd.action) || cmd.entrance)
        throw new Error('Only a script change on the next call can be sent to the parked game');
      return sendCommand(original, cmd);
    },
    get publication() {
      if (!game?.lines?.length && !game?.rewards?.length) return game?.project;
      const project = { version: 1, save: game.save, ...game.project };
      if (game.lines?.length) {
        const active = new Map((project.texts || []).map(t => [t.id, t]));
        for (const t of game.lines) active.set(t.id, t);
        project.texts = [...active.values()];
      }
      if (game.rewards?.length) {
        const active = new Map();
        for (const r of [...(project.rewards || []), ...game.rewards]) active.set(r.id + '/' + r.row, r);
        project.rewards = [...active.values()];
      }
      return project;
    },
    get hasLiveData() { return !!(game?.lines?.length || game?.rewards?.length); },
    get project() { return game?.project; }, get courses() { return game?.project?.courses; }, get setup() { return game?.setup; }, get parked() { return !!original; },
    get ready() { return !!game?.ready; }, get checkpoint() { return game?.save; },
    get paused() { return game ? !!Atomics.load(game.control, 2) : true; },
    get frame() { return game?.frame; }, get arrivalFrame() { return game?.arrivalFrame; } };
}
