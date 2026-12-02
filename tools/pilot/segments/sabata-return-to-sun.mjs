import first from './sabata-sunlit-lunge.mjs';

export default {
  id: 'sabata-return-to-sun',
  title: 'Sabata - draw three lunges into sunlight',
  save: first.save,
  witnesses: first.witnesses,
  *play(p) {
    if (!(yield* first.play(p))) return false;
    const boss = () => p.observe().enemies.find(actor => actor.kind === 'Sabata');
    const life = boss()?.life;
    if (life !== 1562 || p.life !== 280) return false;
    p.beginFight('Sabata - return to the sunlit lane');
    p.caption('Reclaim the center while Sabata retreats east');
    for (const [x, z] of [[2432, 1544], [2432, 2150], [2432, 2432]]) {
      const step = yield* p.act('walk', { x, z, frames: 80, tolerance: 22 });
      if (!step.ok) return false;
    }
    // In this arena the center column stays clear between the south row
    // and the light. Give his southward retreat room until he commits north.
    let committed = false;
    for (let i = 0; i < 40; i++) {
      const sabata = boss();
      if (sabata?.tell === 'Sabata_UpdateLungeApproach' && sabata.phaseFrame >= 2 &&
          Math.hypot(sabata.x - p.position.x, sabata.z - p.position.z) < 530) {
        committed = true;
        break;
      }
      yield* p.wait(10);
    }
    if (!committed) return false;
    p.caption('Draw the lunge north. Leave room for the pursuit spin');
    const retreat = yield* p.act('walk', { x: 2432, z: 1665, frames: 75, tolerance: 20 });
    if (!retreat.ok || !(yield* p.until(() => boss()?.life <= life - 50, 380))) return false;
    p.caption('The second pass costs Sabata another 50 HP');
    if (!(yield* p.until(() => boss()?.life <= life - 100, 380))) return false;
    p.caption('The next approach crosses the light again');
    yield* p.wait(38);
    const completed = boss()?.life === life - 100 && p.life === 280;
    p.endFight(completed);
    return completed;
  },
};
