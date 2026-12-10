// Probe: bank 0044 (4855, story 139) to cutscene 85 in 4906 (Trinity and the cutscene Nidhoggr,
// Nidhoggr_CreateCutscene) and on to the scene reset that kills it (Nidhoggr_DestroyCutscene)
// and creates the deck Nidhoggr. Logs scenes, story, life, dialogue and the sprite-list head.
import { guardedNavigate } from '../story.mjs';
const DOORS = (process.env.DOORS ?? 'CD23,CD23').split(',');
export default {
  save: 'build/saves/0044.sav',
  rawBattery: true,
  *play(p) {
    yield* p.continueSave();
    yield* p.wait(30);
    p.beginSegment();
    const log = (...a) => console.log(p.frame, p.tick, p.scene, p.story, 'life', p.life, JSON.stringify(p.position), ...a);
    log('start');
    let lastLife = p.life;
    p.onSample = () => {
      const life = p.life;
      if (life !== undefined && life !== lastLife) {
        log('life', lastLife, '->', life, JSON.stringify(p.observe().enemies.map(e => [e.kind, e.x, e.z, e.life])));
        lastLife = life;
      }
    };
    for (const door of DOORS) {
      const scene = p.scene;
      const end = p.frame + 3000;
      let route = null;
      while (p.frame < end && p.scene === scene) {
        if (p.observe().dialogue.open) { yield* p.tap('a', 12); continue; }
        route = process.env.GUARD ? yield* guardedNavigate(p, door, { frames: 600, eventWait: 40 }) : yield* p.navigate(door, { frames: 600, eventWait: 40 });
        if (route.reached) break;
      }
      log('door', door, JSON.stringify(route && { reached: route.reached, reason: route.reason }));
      yield* p.wait(60);
    }
    const tasks = () => p.tasks().filter(x => x.update.includes('Nidhoggr')).map(x => x.update).join(',');
    if (process.env.GOTO) {
      const [x, z] = process.env.GOTO.split(',').map(Number);
      const r = yield* p.act('walk', { x, z, frames: 400, tolerance: 24 });
      log('walk', r.ok);
      if (process.env.FACE) yield* p.hold(process.env.FACE, 2);
      yield* p.wait(10);
      yield* p.tap('a', 12);
    }
    const end = p.frame + Number(process.env.FRAMES ?? 5000);
    let last = '';
    while (p.frame < end) {
      const t = tasks(), s = `${p.scene}/${p.story}/${t}`;
      if (s !== last) { log('tasks', t); last = s; }
      if (p.observe().dialogue.open) yield* p.tap('a', 12);
      else yield* p.wait(2);
      if (t === 'Nidhoggr_Update') break;
    }
    log('end', JSON.stringify(p.summary().rooms.map(r => [r.scene, r.damage])));
    return 'done';
  },
};
