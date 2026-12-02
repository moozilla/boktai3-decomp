// Dog_UpdateLeapWindup records Django's position and Dog_LeapTowardTarget
// attacks that lane. Approach the Hot Dog from the west flank while its
// entry animation is still running, then finish during its ground reaction.
export function* defeatHotDog(p) {
  const dog = () => p.observe().enemies.find(e => e.kind === 'Dog');
  if (!dog() || !(yield* p.quickChange({ gun: false })).done) return false;
  p.caption('Approach the Hot Dog on the west side before it can leap');
  for (const [x, z] of [[640, 1880], [640, 1080]]) {
    if (!(yield* p.walkTo(x, z, { tolerance: 22, frames: 120 }))) return false;
  }
  for (let opening = 0; opening < 2 && dog(); opening++) {
    if (Math.hypot(dog().x - p.position.x, dog().z - p.position.z) > 205)
      yield* p.walkTo(dog().x, dog().z, { tolerance: 24, frames: 8 });
    if (dog()) yield* p.strike(dog(), { combo: 3 });
  }
  return !dog();
}

// Vorn_UpdatePursuitDistance commits to the horizontal north lane. Throw
// the grenade into the oncoming pass. Step into range during the pause,
// let Vorn travel to the far wall, then catch the return with a combo.
export function* defeatVorn(p) {
  const vorn = () => p.observe().enemies.find(e => e.kind === 'Vorn');
  if (!vorn()) return false;
  p.caption('Refill Energy and prepare the Bomber for Vorn');
  if (!(yield* p.useItem(13)) || !(yield* p.equipLens(2)).done ||
      !(yield* p.equipFrame(9)).done) return false;
  const stand = yield* p.navigate([1408, 906], { frames: 300, tolerance: 27, avoidEnemies: false });
  if (!stand.reached) return false;
  const ready = yield* p.until(() => {
    const e = vorn(), q = p.position;
    return e && e.x >= 2110 && e.x <= 2160 && e.y === q.y &&
      Math.abs(e.z - q.z) < 75 && e.facing > 100 && e.facing < 154;
  }, 800);
  if (!ready) return false;
  p.caption('Throw into the oncoming charge');
  const life = vorn().life;
  yield* p.chargeAndShoot(vorn(), 2, 45);
  if (!vorn() || vorn().life >= life || vorn().tell !== 'Vorn_UpdateStaggerRecovery') return !vorn();
  yield* p.hold('select', 6);
  yield* p.hold('select+r', 4);
  yield* p.wait(25);
  if (p.observe().player.weapon.kind !== 'sword') return false;
  yield* p.strike(vorn(), { combo: 3 });
  if (!vorn()) return true;
  p.caption('Give the charge room to pass before closing again');
  yield* p.walkTo(vorn().x - 145, vorn().z, { tolerance: 25, frames: 20 });
  yield* p.face(vorn());
  yield* p.wait(50);
  if (!vorn()) return true;
  yield* p.walkTo(vorn().x - 145, vorn().z, { tolerance: 25, frames: 20 });
  p.caption('Finish the return pass with a close sword combo');
  yield* p.strike(vorn(), { combo: 3 });
  return !vorn();
}
