import { clearIvy, ivies, takeControl } from '../tactics/ivy.mjs';

export default {
  id: 'ancient-tree-ivy',
  title: 'Ancient Tree - burn out the Ivy with the Gun Del Sol',
  save: 'build/saves/0019.sav',
  *play(p) {
    yield* p.continueSave();
    if (!(yield* takeControl(p, q => q.scene === 3363))) return false;
    if (p.story !== 66 || p.life !== 160) return false;
    p.beginSegment();
    p.review('expected', { scene: 3363, story: 66, playerLife: 160 });
    p.caption('Up the root to the first hall');
    yield* p.walkTo(1664, 1400, { frames: 400 });
    if (!(yield* takeControl(p, q => q.scene === 3373))) return false;
    p.caption('Past the Golems to the Ivy room');
    const route = yield* p.navigate('CD23', { frames: 1500, eventWait: 40 });
    if (!route.reached || !(yield* takeControl(p, q => q.scene === 3377 && ivies(q).length === 3))) return false;
    p.caption('Fit the Sol lens: only a sunlight shot keeps an Ivy down');
    if (!(yield* p.equipLens(0)).done) return false;
    p.beginFight('Ivy');
    p.caption('Cut each Ivy low with the sword, finish it with one sunlight shot');
    const done = yield* clearIvy(p);
    p.endFight(done);
    if (!done) return false;
    p.caption('The Ivy room is clear');
    yield* p.wait(60);
    p.review('expected', { scene: 3377, story: p.story, playerLife: p.life });
    const score = p.summary();
    return score.strikes > 0 && score.connected === score.strikes && !score.healingItems;
  },
};
