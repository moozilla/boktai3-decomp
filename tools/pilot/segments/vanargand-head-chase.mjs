// Bank 0071 (Worst Ending part 2): the coffin bike flees the Vanargand head
// along scene 6322. A ScriptObjectPool at course x 29440 runs proc 6334,
// which ends the chase and moves on to 6323. The head spits fireballs and
// ice blocks roll across the lanes; the bike's HP is at bike + 0x74 (630).
// Played on the unchanged bank battery, from the title through Continue.

const course = 29440;

function bikeTask(p) {
  const t = p.tasks().find(task => !task.dead && task.update === 'CoffinBike_UpdateTask');
  return t ? Number(t.task) : 0;
}

export function* bankContinue(p) {
  // The bank smoke prefix: title, Continue, load. The chase has no field position.
  yield* p.wait(949); yield* p.hold('a', 6); yield* p.wait(144); yield* p.hold('start', 6);
  yield* p.wait(144); yield* p.hold('a', 6); yield* p.wait(144); yield* p.hold('a', 6); yield* p.wait(400);
}

// Tap through the opening exchange until the race's stage icon appears
// (proc 6308 creates it when the exchange finishes).
export function* chaseStart(p) {
  const icon = () => p.tasks().some(t => !t.dead && t.update === 'StageIconDisplay_Tick');
  for (let i = 0; i < 900 && !icon(); i++) {
    if (p.observe().dialogue.open) yield* p.tap('a', 6); else yield* p.wait(8);
  }
  return icon();
}

// Short lookahead: try each lane input for `step` frames, then the first
// steady continuation that loses no HP over the horizon (or the cheapest);
// keep the input that loses the least HP, then gains the most ground.
export function* ride(p, { frames = 9000, step = 8, horizon = 60, done } = {}) {
  const bike = bikeTask(p);
  const hp = () => p.u16(bike + 0x74);
  const x = () => (p.u32(bike + 0x28) | 0) >> 12;
  const options = ['l', 'l+up', 'l+down', 'up', 'down', 0];
  const follow = ['l', 'l+up', 'l+down', 0, 'up', 'down'];
  const end = p.frame + frames;
  while (p.frame < end && !done(p)) {
    if (!bikeTask(p)) return false;
    let best = null;
    for (const keys of options) {
      let after = null;
      for (const cont of follow) {
        p.checkpoint('ride');
        const before = hp();
        yield* p.hold(keys, step);
        yield* p.hold(cont, horizon);
        const lost = before - hp(), dead = hp() === 0 || !bikeTask(p), ahead = x();
        p.rewind('ride');
        const cost = (dead ? 1e6 : 0) + lost * 100 - ahead;
        if (!after || cost < after) after = cost;
        if (lost === 0 && !dead) break;
      }
      if (!best || after < best.cost) best = { keys, cost: after };
    }
    yield* p.hold(best.keys, step);
  }
  return done(p);
}

export default {
  id: 'vanargand-head-chase',
  title: 'Worst ending - outrun the Vanargand head on the coffin bike',
  save: 'build/saves/0071.sav',
  rawBattery: true,
  *play(p) {
    yield* bankContinue(p);
    if (p.scene !== 6322 || p.story !== 189) return false;
    p.review('expected', { scene: 6322, story: 189 });
    p.caption('Ride the coffin bike away from the head');
    if (!(yield* chaseStart(p))) return false;
    const bike = bikeTask(p);
    const won = yield* ride(p, { done: q => q.scene !== 6322 || ((q.u32(bike + 0x28) | 0) >> 12) > course + 64 });
    console.log('ride', won, p.frame, p.scene, (p.u32(bike + 0x28) | 0) >> 12, p.u16(bike + 0x74));
    if (!won) return false;
    if (!(yield* p.until(q => q.scene !== 6322, 900))) return false;
    yield* p.wait(60);
    p.review('expected', { scene: p.scene, story: p.story });
    console.log('end', p.frame, p.scene, p.story);
    return true;
  },
};
