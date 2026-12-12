// Browser end of the existing port worker. Commands go through a single
// bounded mailbox. The sender waits for the previous command to be consumed,
// never blocks a person from interrupting a long input sequence.
export function createSession({ canvas, onState, onError }) {
  const ctx = canvas.getContext('2d', { alpha: false });
  const image = ctx.createImageData(240, 160);
  let game = null, assets = null, number = 0;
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
  function close(message = 'Checkpoint changed') {
    if (!game) return;
    const prev = game;
    game = null;
    clearTimeout(prev.timer);
    prev.worker?.terminate();
    prev.node?.disconnect();
    prev.fail(new Error(message));
    for (const w of prev.waiting.values()) w.reject(new Error(message));
    prev.waiting.clear();
  }

  function boot(save, mods = false) {
    close();
    return new Promise((done, fail) => {
      if (!crossOriginIsolated) return fail(new Error('Use the local Studio server on localhost or 127.0.0.1'));
      const mailbox = new SharedArrayBuffer(8 + 262144);
      const s = game = {
        control: new Int32Array(new SharedArrayBuffer(32)),
        header: new Int32Array(mailbox, 0, 2), data: new Uint8Array(mailbox, 8),
        waiting: new Map(), queue: [], ready: false, frame: 0, fail, save,
        audioBuffer: new SharedArrayBuffer(16 + 8 * 16384),
      };
      Atomics.store(s.control, 3, 232);
      const error = text => {
        if (game !== s) return;
        close(text);
        onError(text);
      };
      s.timer = setTimeout(() => error('The game did not start within a minute'), 60000);
      assets ||= Promise.all([bytes('game.wasm'), bytes('rom.gba')]).catch(e => { assets = null; throw e; });
      Promise.all([assets, save ? bytes('save/' + encodeURIComponent(save)) : null]).then(([[wasm, rom], data]) => {
        if (game !== s) return;
        const worker = s.worker = new Worker('/play/worker.js', { type: 'module' });
        const arrival = state => {
          clearTimeout(s.timer);
          s.ready = true;
          s.arrivalFrame = state.frame;
          onState(state);
          done(state);
        };
        worker.onerror = e => error(e.message || 'The game worker stopped');
        worker.onmessage = ({ data: m }) => {
          if (s !== game) return;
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
              onState(state);
              w.resolve(state);
            }
          } else if (m.type === 'arrival') arrival(m.state);
          else if (m.type === 'fatal') error(m.text);
        };
        attachAudio(s);
        worker.postMessage({ wasm, rom, save: data, live: true, mods,
          controlBuffer: s.control.buffer, mailboxBuffer: mailbox, audioBuffer: s.audioBuffer });
      }).catch(e => error(e.message));
    });
  }

  function pump(s) {
    if (s !== game || !s.queue.length) return;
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

  async function command(cmd) {
    const s = game;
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
  return { command, input, boot, close, enableSound,
    get ready() { return !!game?.ready; }, get checkpoint() { return game?.save; },
    get paused() { return game ? !!Atomics.load(game.control, 2) : true; },
    get frame() { return game?.frame; }, get arrivalFrame() { return game?.arrivalFrame; } };
}
