// Survey: for each bank checkpoint (build/saves/NNNN.sav, or SAVES=a,b,...), continue and print
// the scene, the story and the item bag (GameState +0xA0).
// node tools/pilot/probes/bags-survey.mjs [FIRST LAST]
import fs from 'node:fs';
import { openPilot } from '../pilot.mjs';

const [first = 0, last = 84] = process.argv.slice(2).map(Number);
const saves = process.env.SAVES ? process.env.SAVES.split(',') : [];
if (!saves.length)
  for (let n = first; n <= last; n++) saves.push(`build/saves/${String(n).padStart(4, '0')}.sav`);
fs.mkdirSync('build/play19/probe', { recursive: true });
for (const save of saves) {
  if (!fs.existsSync(save)) continue;
  const out = fs.mkdtempSync('build/play19/probe/bags-');
  const pilot = await openPilot({ save, out, rawBattery: true });
  let row;
  try {
    pilot.run(function* (p) {
      yield* p.continueSave();
      yield* p.wait(30);
      const b = p.lib.bags();
      row = { save, scene: p.scene, story: p.story, items: b.items.join(','),
        valuables: b.valuables.join(',') };
      return true;
    });
  } catch (e) { row = { save, error: String(e).slice(0, 80) }; }
  console.log(JSON.stringify(row));
}
