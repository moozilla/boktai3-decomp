import first from './sabata-sunlit-lunge.mjs';

export default {
  id: 'sabata-return-to-sun',
  title: 'Sabata - six passes through sunlight',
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
    if (boss()?.life !== life - 100 || p.life !== 280) return false;
    const center = function* (z) {
      return (yield* p.act('walk', { x: 2440, z, frames: 95, tolerance: 19 })).ok && p.life === 280;
    };
    const closeAttack = (distance, tells) => {
      const a = boss(), q = p.position;
      return a && a.z >= q.z && Math.hypot(a.x - q.x, a.z - q.z) < distance &&
        tells.includes(a.tell);
    };
    const pursuit = ['Sabata_UpdateLungeApproach', 'Sabata_UpdatePursuitSpin'];

    yield* p.wait(120);
    p.caption('Step out toward the center to restart the pursuit');
    if (!(yield* center(2350)) || !(yield* p.until(() => closeAttack(450, pursuit), 300))) return false;
    if (!(yield* center(1690)) || !(yield* p.until(() => boss()?.life <= life - 150, 400))) return false;
    p.caption('Hold the edge of the patch for the return from the east');
    if (!(yield* p.until(() => boss()?.life <= life - 200, 340)) || p.life !== 280) return false;

    yield* p.wait(169);
    p.caption('Close the gap while he waits south of the light');
    if (!(yield* center(2260)) ||
        !(yield* p.until(() => closeAttack(490, [...pursuit, 'Sabata_UpdateRepeatedShot']), 200))) return false;
    p.caption('Back into the light when he starts the approach');
    if (!(yield* center(1688)) || !(yield* p.until(() => boss()?.life <= life - 250, 160))) return false;
    yield* p.wait(24);
    const completed = boss()?.life === life - 250 && p.life === 280;
    p.endFight(completed);
    return completed;
  },
};
