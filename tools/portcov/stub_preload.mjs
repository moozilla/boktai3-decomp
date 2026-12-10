// Arms the stub build's run-time stub (port/game/stub.c) in every game module this
// process instantiates, from PORT_STUB=ADDRESS:MODE (hex address, Thumb bit ignored;
// mode 1 returns zero, 2 the first argument or 1, 3 counts entries and runs the original). Load it first, or preload it into a
// tool that opens its own sessions:
//   PORT_STUB=0805F87C:1 node --import ./tools/portcov/stub_preload.mjs tools/portcov/conformance/X.mjs ...
// At exit, PORT_STUB_HITS (a file path), if set, receives the stubbed entries summed over
// every instance (each boot is a new instance). Without PORT_STUB nothing is patched.
import fs from 'node:fs';

export const stubbed = [];

export function parseStub(text) {
  const match = /^(?:0x)?([0-9A-Fa-f]{7,8}):([123])$/.exec(text ?? '');
  if (!match) throw new Error(`PORT_STUB must be ADDRESS:MODE (mode 1, 2 or 3), got ${text}`);
  return { address: parseInt(match[1], 16) & ~1, mode: Number(match[2]) };
}

export function stubHits() {
  return stubbed.reduce((sum, instance) => sum + instance.exports.port_stub_hits(), 0);
}

if (process.env.PORT_STUB) {
  const { address, mode } = parseStub(process.env.PORT_STUB);
  const Original = WebAssembly.Instance;
  const arm = instance => {
    if (!instance.exports.port_stub_arm) return instance;
    instance.exports.port_stub_arm(address, mode);
    stubbed.push(instance);
    return instance;
  };
  class StubInstance extends Original {
    constructor(module, imports) {
      super(module, imports);
      if (!this.exports.port_stub_arm && this.exports.port_game_run)
        throw new Error('PORT_STUB needs the stub build (port/build_game.py --stub)');
      arm(this);
    }
  }
  WebAssembly.Instance = StubInstance;
  const instantiate = WebAssembly.instantiate;
  WebAssembly.instantiate = async (...args) => {
    const result = await instantiate(...args);
    arm(result.instance ?? result);
    return result;
  };
  if (process.env.PORT_STUB_HITS)
    process.on('exit', () => fs.writeFileSync(process.env.PORT_STUB_HITS, `${stubHits()}\n`));
}
