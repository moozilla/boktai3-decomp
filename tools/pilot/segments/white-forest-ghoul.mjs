import { waitForControl } from '../tactics/muspell-lun.mjs';

const ghoulAddress = 0x0200f174;

// This is the selected second attempt on the held-back 3917 encounter.
// Keep the same opening movement and equipment as the scored first attempt.
export default {
  id: 'white-forest-ghoul',
  title: 'White Forest Ghoul - attempt 2',
  save: 'build/saves/0029.sav',
  witnesses: [
    { name: '3917 Ghoul HP', address: ghoulAddress + 0x9c, size: 2 },
    { name: '3917 Ghoul action phase', address: ghoulAddress + 0x2a8, size: 2 },
  ],
  *play(p) {
    yield* p.continueSave();
    for (const [door, destination] of [
      ['CD23', 3874], ['CD25', 3905], ['CD23', 3911], ['CD23', 3917],
    ]) {
      if (!(yield* waitForControl(p))) return false;
      yield* p.navigate(door, { frames: 1050, depth: 4, beam: 3, eventWait: 50 });
      if (p.scene !== destination) return false;
      yield* p.wait(22);
    }
    if (!(yield* waitForControl(p))) return false;
    const { player, enemies } = p.observe();
    const ghoul = enemies.find(actor => actor.kind === 'Ghoul');
    if (p.story !== 96 || player.life !== 220 || player.weapon.sword !== 10 || player.weapon.lens !== 0 ||
        ghoul?.id !== ghoulAddress || ghoul.life !== 175) return false;
    const start = p.frame;
    p.beginSegment();
    p.beginFight('Ghoul in White Forest 3917');
    p.caption('Attempt 2 - check the direct approach');
    yield* p.walkTo(896, 1402, { frames: 54, tolerance: 25 });
    p.caption('The wall blocks the direct line. Circle down the ramp');
    for (const [x, z] of [[640, 1910], [1120, 1910], [1152, 1665], [1152, 1488]]) {
      const last = z === 1488;
      if (!(yield* p.walkTo(x, z, { frames: last ? 30 : 80, tolerance: last ? 18 : 24 }))) return false;
    }
    const opening = p.observe().enemies.find(actor => actor.id === ghoul.id);
    if (opening?.tell !== 'SceneActorReaction_PlayAnimationBUntilComplete' || opening.hitLock) return false;
    p.caption('The Ghoul is still turning. Land one timed combo');
    yield* p.strike(opening, { combo: 3 });
    const actor = p.read(ghoul.id, 'struct RoomActor');
    const complete = actor.health <= 0 && actor.state2A8 === 3;
    if (complete) p.caption('Three contacts. The disc never leaves his hand');
    yield* p.wait(20);
    p.endFight(complete);
    const score = p.summary();
    return complete && p.frame - start <= 900 && score.strikes === 3 && score.connected === 3 &&
      score.fights[0].damage === 0 && p.life > 0;
  },
};
