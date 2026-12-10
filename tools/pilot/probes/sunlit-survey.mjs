// Survey: for each bank checkpoint (build/saves/NNNN.sav), continue and report the scene, the
// story, the area-effect (sunlit patch) entries and the enemies present.
// node tools/pilot/probes/sunlit-survey.mjs [FIRST LAST]
import fs from 'node:fs';
import { openPilot } from '../pilot.mjs';

const [first = 0, last = 82] = process.argv.slice(2).map(Number);
for (let n = first; n <= last; n++) {
  const save = `build/saves/${String(n).padStart(4, '0')}.sav`;
  if (!fs.existsSync(save)) continue;
  const out = fs.mkdtempSync('build/play18/probe/survey-');
  const pilot = await openPilot({ save, out, rawBattery: true });
  let row;
  try {
    pilot.run(function* (p) {
      yield* p.continueSave();
      yield* p.wait(30);
      const m = p.u32(0x0200010c), entries = [];
      const count = m ? p.u16(m + 38) & 0xff : 0;
      const s16 = v => (v << 16) >> 16;
      for (let i = 0; i < count; i++) {
        const e = m + 44 + i * 168;
        entries.push([p.u16(e + 154) & 0xff, s16(p.u16(e + 160)), s16(p.u16(e + 162)),
          s16(p.u16(e + 164)), s16(p.u16(e + 166))]);
      }
      const o = p.observe();
      row = { n, scene: p.scene, story: p.story, count, entries,
        enemies: o.enemies.map(e => e.kind).join(',') };
      return true;
    });
  } catch (e) { row = { n, error: String(e).slice(0, 80) }; }
  console.log(JSON.stringify(row));
}
