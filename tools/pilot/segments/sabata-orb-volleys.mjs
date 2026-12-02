import opening from './sabata-ice-lanes.mjs';

export default {
  id: 'sabata-orb-volleys',
  title: 'Sabata - dodge the summoned orbs',
  save: opening.save,
  witnesses: opening.witnesses,
  *play(p) {
    if (!(yield* opening.play(p))) return false;
    const start = p.frame;
    const boss = () => p.observe().enemies.find(enemy => enemy.kind === 'Sabata');
    const ready = (x, z, tolerance, frames) =>
      p.act('walk', { x, z, tolerance, frames });
    const clock = ticks => p.wait(start + ticks - p.frame);
    const summon = 'Sabata_UpdateSummonSpinSequence';
    p.beginSegment();
    p.beginFight('Sabata final-phase orb volleys');
    p.caption('Sabata calls up a ring of dark orbs');
    for (let page = 0; page < 130 && p.frame < start + 680; page++) {
      if (p.observe().dialogue.open) {
        yield* p.tap('a', 8);
        yield* p.wait(18);
      } else {
        yield* p.wait(6);
      }
      if (boss()?.tell === summon && !(p.status().player.flags & 0x40000)) break;
    }
    if (boss()?.tell !== summon || p.frame !== start + 650 || p.life !== 280) return false;

    p.caption('Step south outside the ring and wait for the blast');
    if (!(yield* ready(3252, 1750, 16, 54)).ok) return false;
    yield* clock(775);
    p.caption('Move back in as the first orb flies past');
    if (!(yield* ready(3252, 1540, 16, 54)).ok || p.life !== 280) return false;
    const nearOpening = () => {
      const enemy = boss(), q = p.position;
      return enemy && !(enemy.flags & 4) && Math.hypot(enemy.x - q.x, enemy.z - q.z) < 235 &&
        p.status().player.mode <= 1;
    };
    for (const [hp, life, caption] of [
      [402, 280, 'Tap his guard to draw the lunge'],
      [317, 280, 'Counter as the lunge turns into a spin'],
      [275, 260, 'The spin clips Django once'],
      [233, 260, 'One more hit forces Sabata to retreat'],
    ]) {
      if (!(yield* p.until(nearOpening, 200))) return false;
      p.caption(caption);
      yield* p.strike(boss());
      if (boss()?.life !== hp || p.life !== life) return false;
    }

    p.caption('Flank the new ring along the eastern lane');
    for (const [x, z] of [[3190, 1536], [3190, 1920], [3190, 3456]]) {
      if (!(yield* ready(x, z, 17, 150)).ok || p.life !== 260) return false;
    }
    yield* clock(1111);
    p.caption('Sprint north as Sabata throws the orb');
    for (const [x, z] of [[3190, 3080], [3190, 3180], [3130, 3300]]) {
      if (!(yield* ready(x, z, 17, 150)).ok || p.life !== 260) return false;
    }
    yield* clock(1178);
    p.caption('Turn back after the blast and draw the lunge again');
    yield* p.strike(boss());
    if (boss()?.life !== 233 || p.life !== 260) return false;
    yield* clock(1211);
    p.caption('Counter the landing. Sabata has 148 HP left');
    yield* p.strike(boss());
    const complete = boss()?.life === 148 && p.life === 260;
    p.endFight(complete);
    const score = p.summary();
    return complete && p.frame - start <= 1240 && score.strikes === 6 && score.connected === 6;
  },
};
