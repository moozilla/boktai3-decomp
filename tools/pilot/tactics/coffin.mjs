// MovingPlatform_UpdateFollowers tracks Django and the tether independently.
// Board until both attachment flags are set, ride the whole leg, then leave
// the floor once it docks. A floor's tether status also suspends grip drain.
export function* rideWithCoffin(p, id, axis, near, far, travel, leaveFrames) {
  const floor = () => p.platforms().find(f => f.id === id);
  for (let i = 0; i < 820; i++) {
    const f = floor();
    if (f?.docked && f[axis] === near && f.timer < 37) break;
    if (!f || p.observe().coffin?.locked) return false;
    yield* p.drag(0, 1);
  }
  const departure = floor();
  if (!departure?.docked || departure[axis] !== near) return false;
  for (let i = 0; i < 24; i++) {
    yield* p.drag(travel, 4);
    const f = floor();
    if (f?.player && f.coffin) break;
  }
  if (!floor()?.player || !floor().coffin) return false;
  p.caption('Both aboard. Ride until the floor docks');
  for (let i = 0; i < 500; i++) {
    const f = floor();
    if (!f?.player || !f.coffin) return false;
    if (f.docked && f[axis] === far) {
      yield* p.drag(travel, leaveFrames);
      return p.observe().coffin?.attached === true;
    }
    yield* p.drag(0, 1);
  }
  return false;
}

// TetherActor_UpdateSecondaryLock reloads grip and begins a 128-frame
// warning. TetherActor_UpdateRecoveryState then creates a damaging burst.
// Set it down on a roomy landing and move more than 256 units away.
export function* restOnLanding(p) {
  for (let i = 0; i < 2; i++) {
    const rest = yield* p.dragTo([1792, 1920], { tolerance: 42, frames: 220 });
    if (!rest.reached) return false;
  }
  p.caption('Park the coffin on the wide landing');
  yield* p.wait(1);
  for (let i = 0; i < 160 && !p.observe().coffin?.locked; i++) yield* p.drag(0, 1);
  if (!p.observe().coffin?.locked) return false;
  yield* p.wait(3);
  p.caption('Let go and clear the recovery burst');
  const cover = yield* p.navigate([1664, 2298], { tolerance: 30, frames: 200 });
  if (!cover.reached) return false;
  const clear = yield* p.until(() => {
    const c = p.observe().coffin;
    return c && !c.locked && c.mode !== 2;
  }, 480);
  if (!clear) return false;
  const c = p.observe().coffin;
  yield* p.walkTo(c.x, c.z + 110, { frames: 70, tolerance: 25 });
  yield* p.face(p.observe().coffin);
  yield* p.drag(0, 3);
  return p.observe().coffin?.attached === true;
}
