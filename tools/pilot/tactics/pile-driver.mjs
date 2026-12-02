// Pirate Island approach. The first script takes control at the outer ring.
// After it restores control, the inner ring takes the coffin into the rig.
export function* dockPirateCoffin(p) {
  const released = () => p.position && !(p.status().player.flags & 0x40000);
  const pull = function* (stop, steps) {
    yield* p.face(p.observe().coffin);
    yield* p.drag(0, 3);
    for (let i = 0; i < steps && p.observe().coffin?.attached && !stop(); i++) {
      yield* p.drag('down+left', 4);
    }
  };
  const advance = function* (until, steps) {
    for (let i = 0; i < steps; i++) {
      const room = p.observe();
      if (until(room)) return true;
      if (room.dialogue.open) yield* p.tap('a', 12);
      else yield* p.wait(12);
    }
    return until(p.observe());
  };

  if (!(yield* p.walkTo(1920, 545, { tolerance: 16, frames: 35 }))) return false;
  yield* pull(() => p.position.z >= 1550, 36);
  if (!(yield* advance(room => room.pileDriver, 80))) return false;
  if (!(yield* p.until(released, 90))) return false;
  if (!(yield* p.walkTo(1920, 1425, { tolerance: 16, frames: 65 }))) return false;
  p.caption('Tow Trinity into the inner ring');
  yield* pull(() => p.observe().pileDriver?.phase !== 0, 42);
  return yield* advance(room => room.pileDriver?.phase === 3 && !room.dialogue.open && released(), 85);
}

// PileDriverSubject_ApplyContact credits shots only in state 2. The four
// firing positions approach the sockets from the inside of their ring.
export function* armPirateGenerators(p) {
  if (!(yield* p.quickChange({ gun: true })).done) return false;
  for (const [index, x, z, side] of [[3, 1844, 2140, 'South'], [0, 1610, 1996, 'West'],
    [2, 1996, 1640, 'North'], [1, 2200, 1844, 'East']]) {
    if (!(yield* p.walkTo(x, z, { frames: 95, tolerance: 14 }))) return false;
    const subject = p.observe().pileDriver?.subjects[index];
    if (subject?.state !== 2 || subject.cooldown) return false;
    p.caption(`${side} generator. One shot from the inside`);
    yield* p.chargeAndShoot(subject.home, 2, 28);
    if (p.observe().pileDriver?.subjects[index].state < 3) return false;
  }
  return yield* p.until(() => {
    const panel = p.observe().pileDriver;
    return panel?.active === 4 && panel.subjects.every(s => s.state === 4 && s.progress === s.limit);
  }, 100);
}
