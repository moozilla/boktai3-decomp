// node tools/pilot/retake/states.mjs build/pilot/ID/movie.json OUT.json [EVERY]
// Replay a kept pilot movie on the port, pad and sensor only, and write the
// state at each input poll: tick, frame, scene, story, life, position, enemies.
import fs from 'node:fs';
import { openPilot } from '../pilot.mjs';

const [, , file, outFile, every = '1'] = process.argv;
const take = JSON.parse(fs.readFileSync(file, 'utf8'));
const pilot = await openPilot({ save: take.save, out: 'build/pilot/retake-states', rawBattery: true });
const solar = new Map(take.solar.map(([f, v]) => [f, v]));
const rows = [];
pilot.run(function* (p) {
  let lastTick = -1;
  for (let f = 0; f < take.movie.length; f++) {
    if (solar.has(f)) p.setSun(solar.get(f));
    yield* p.hold(take.movie[f], 1);
    if (p.tick !== lastTick) {
      lastTick = p.tick;
      if (p.tick % Number(every) && f < take.movie.length - 30) continue;
      const o = p.observe();
      rows.push({ tick: p.tick, frame: p.frame, scene: p.scene, story: p.story, life: p.life,
        position: p.position && [p.position.x, p.position.y, p.position.z],
        enemies: (o.enemies ?? []).map(e => [e.kind, e.life]) });
    }
  }
});
fs.writeFileSync(outFile, JSON.stringify(rows));
console.log(rows.length, 'rows; last', JSON.stringify(rows.at(-1)), 'polls in take', take.readFrames.length);
