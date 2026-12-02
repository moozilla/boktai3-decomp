import opening from './sabata-solar-flare.mjs';

export default {
  id: 'sabata-ice-lanes',
  title: 'Sabata - around the ice lanes',
  save: opening.save,
  witnesses: opening.witnesses,
  *play(p, { continuous = false } = {}) {
    if (!(yield* opening.play(p, { continuous }))) return false;
    const start = p.frame;
    const boss = () => p.observe().enemies.find(enemy => enemy.kind === 'Sabata');
    const walk = function* (x, z) {
      return (yield* p.act('walk', { x, z, frames: 100, tolerance: 19 })).ok && p.life === 280;
    };
    const landing = () => boss()?.tell === 'Sabata_UpdateDelayedFinish' && !(boss().flags & 4);
    if (!continuous) p.beginSegment();
    const before = p.summary();
    p.beginFight('Sabata ice lanes');
    p.caption('Wait for Sabata to raise the ice traps');
    yield* p.wait(27);
    for (let page = 0; page < 10 && p.frame < start + 207; page++) {
      yield* p.wait(30);
      if (p.observe().dialogue.open) yield* p.tap('a', 8);
    }
    if (p.observe().dialogue.open || boss()?.life !== 805) return false;

    p.caption('Go north of the spikes and meet him on the west lane');
    if (!(yield* walk(2450, 1920)) || !(yield* walk(1330, 1920)) ||
        !(yield* p.until(landing, 180))) return false;
    p.caption('Use Sol Prominence at close range as he lands');
    yield* p.face(boss());
    yield* p.hold('a', 2);
    yield* p.wait(4);
    if (!(yield* p.until(() => p.status().player?.mode <= 1, 130)) ||
        p.life !== 280 || boss()?.life !== 565) return false;
    yield* p.wait(3);

    p.caption('Take the north lane to the next safe opening');
    for (const [x, z] of [[2432, 1920], [3200, 1920], [3260, 1570]]) {
      if (!(yield* walk(x, z))) return false;
    }
    if (!(yield* p.until(() => {
      const player = p.status().player;
      return player?.mode <= 1 && player.actionMode === 0;
    }, 290))) return false;
    p.caption('Solar Trance ends. Draw the sword for the next landing');
    if (!(yield* p.quickChange({ gun: false })).done) return false;
    yield* p.wait(3);
    if (!(yield* p.until(() => landing() && boss().x > 3000, 500))) return false;
    p.caption('Strike twice before the frost spreads');
    for (const remaining of [480, 402]) {
      yield* p.strike(boss());
      if (p.life !== 280 || boss()?.life !== remaining) return false;
    }
    p.caption('The two hits force the final phase');
    yield* p.wait(100);
    const complete = boss()?.life === 402 && p.life === 280;
    p.endFight(complete);
    const score = p.summary();
    return complete && p.frame - start <= 1225 &&
      score.strikes - before.strikes === 3 && score.connected - before.connected === 3;
  },
};
