// Make the checkpoint picker show the actual arrival frames. Built locally,
// never served from a directory supplied by a browser.
import fs from 'node:fs';
import path from 'node:path';
import { createHash } from 'node:crypto';
import { fileURLToPath } from 'node:url';
import { openSession, png } from '../../../port/agent/session.mjs';

const root = fileURLToPath(new URL('../../../', import.meta.url));
const out = path.join(root, 'build/studio/play/checkpoints');
fs.mkdirSync(out, { recursive: true });
const revision = createHash('sha256');
for (const name of ['build/port/game/game.wasm', 'port/agent/lib/core.js', 'baserom.gba'])
  revision.update(fs.readFileSync(path.join(root, name)));
const seen = new Set();
for (const folder of ['tests/saves', 'build/saves']) {
  const dir = path.join(root, folder);
  if (!fs.existsSync(dir)) continue;
  for (const name of fs.readdirSync(dir).sort()) {
    const save = path.join(dir, name);
    if (!name.endsWith('.sav') || seen.has(name) || fs.statSync(save).size !== 8192) continue;
    seen.add(name);
    const file = path.join(out, name);
    const hash = revision.copy().update(fs.readFileSync(save)).digest('hex');
    if (fs.existsSync(file + '.png') && fs.existsSync(file + '.json')
        && JSON.parse(fs.readFileSync(file + '.json')).hash === hash) continue;
    try {
      const s = await openSession({ save });
      const result = s.run(function* (g) {
        // Skip drawing the title and menus. Render the final three frames.
        const steps = [...g.lib.continueSave()];
        const last = steps.pop();
        for (const step of steps) yield step;
        yield last.frames - 3;
        s.setRender(true);
        yield 3;
        return { ...g.lib.where(), tasks: g.lib.tasks().map(t => t.update) };
      });
      fs.writeFileSync(file + '.png', png(s.pixels()));
      fs.writeFileSync(file + '.json', JSON.stringify({ ...result, hash }));
      console.log(name, result.scene, result.frame);
    } catch (error) {
      console.warn(name, String(error));
      process.exitCode = 1;
    }
  }
}
