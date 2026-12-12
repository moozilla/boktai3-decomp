// Replay the port's actual keypad reads. Include the PPU comparison even
// on a behavioral difference. A matching picture can hide a wrong random
// state, and a matching player position can hide a bad layer or palette.
import fs from 'node:fs';
import path from 'node:path';
import { clock, holdTicks, lux, runRom } from '../../autopilot/lib/rom.mjs';
import { sampleRegions, sample, readPressedKeys, compareSamples } from '../../autopilot/lib/tick-samples.mjs';

export function record(g, session) {
  let surface;
  const regions = sampleRegions(g.types);
  const reads = [], frames = [], samples = [];
  g.on('Input_UpdatePadStates', () => {
    const ram = new DataView(session.memory.buffer);
    frames.push(g.frameNo);
    reads.push(readPressedKeys(ram));
    samples.push(sample(ram, regions));
  });
  return {
    renderRGB() { surface = session.exports.port_video_set_rgb888(1); },
    get length() { return reads.length; },
    truncate(n) { reads.length = frames.length = samples.length = n; },
    check(save, out) {
      const script = path.join(out, 'run.txt');
      const spec = regions.map(({ address, offset, size }) =>
        address.toString(16) + (offset === undefined ? '' : '+' + offset.toString(16)) + ':' + size.toString(16));
      const tick = (g.addr('Input_UpdatePadStates') & ~1).toString(16);
      const lines = ['trace off', 'rtc ' + Date.parse(clock) / 1000, 'lux ' + lux, 'tick ' + tick,
        'tickdump reads 0:' + reads.length + ' keyinput,' + spec.join(','), ...holdTicks(reads), 'shot final'];
      fs.writeFileSync(script, lines.join('\n') + '\n');
      runRom(script, out, { save, timeout: 30000 });
      const data = fs.readFileSync(path.join(out, 'reads.bin'));
      const size = regions.reduce((n, r) => n + r.size, 0);
      if (data.length !== (2 + size) * reads.length) throw new Error('Incomplete mGBA poll trace');
      const view = new DataView(data.buffer, data.byteOffset, data.byteLength);
      const keys = [], fields = Buffer.alloc(size * reads.length);
      for (let i = 0; i < reads.length; i++) {
        const pos = i * (2 + size);
        keys.push(readPressedKeys(view, pos));
        data.copy(fields, size * i, pos + 2, pos + 2 + size);
      }
      const first = compareSamples(fields, samples, regions, frames, reads, keys);
      const ppm = fs.readFileSync(path.join(out, 'final.ppm'));
      const header = Buffer.from('P6\n240 160\n255\n');
      if (ppm.length !== header.length + 240 * 160 * 3 || !header.equals(ppm.subarray(0, header.length)))
        throw new Error('Unexpected mGBA picture format');
      const rgb = new Uint8Array(session.memory.buffer, surface, 240 * 160 * 4);
      let pixels = 0, pixel = null;
      for (let n = 0, p = header.length; n < 240 * 160; n++, p += 3) {
        if (rgb[n * 4] !== ppm[p] || rgb[n * 4 + 1] !== ppm[p + 1] || rgb[n * 4 + 2] !== ppm[p + 2]) {
          if (!pixels++) pixel = { x: n % 240, y: Math.floor(n / 240),
            port: [...rgb.slice(n * 4, n * 4 + 3)], rom: [...ppm.slice(p, p + 3)] };
        }
      }
      return { polls: reads.length, first, pixels, pixel };
    },
  };
}
