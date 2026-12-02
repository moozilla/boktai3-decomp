// Scene 3588, first wind attack. Hresvelgr_UpdateFacingActionPhase arms
// the gust on action phase 0. Approach Trinity from the downwind side
// during the directional windup, then keep A held and pull back against
// the gust. The boundary thorns count hits on Trinity even if Django
// leaves their reach. See GCL 3595 and Hresvelgr_UpdateFacingActionPhase.
export function* firstGust(pilot) {
  const boss = () => pilot.observe().enemies.find(e => e.kind === 'Hresvelgr');
  const tell = yield* pilot.until(() => {
    const actor = boss();
    return actor?.tell === 'ActorAction_UpdateDirectionalAnimation' && actor.behavior === 1;
  }, 1150);
  if (!tell) return false;
  const trinity = pilot.observe().coffin;
  if (!trinity) return false;
  pilot.caption('The windup gives us time to grab Trinity');
  yield* pilot.walkTo(trinity.x - 55, trinity.z + 64, { tolerance: 24, frames: 38 });
  yield* pilot.face(pilot.observe().coffin);
  yield* pilot.drag(0, 3);
  if (!pilot.observe().coffin?.attached) return false;
  pilot.caption('Hold on and pull against the wind');
  let sawGust = false;
  const end = pilot.frame + 280;
  while (pilot.frame < end) {
    const current = boss();
    if (!current || current.trinityHits || !pilot.observe().coffin?.attached) return false;
    if (current.tell === 'Hresvelgr_UpdateFacingActionPhase') sawGust = true;
    if (sawGust && current.tell === 'Hresvelgr_PlayTargetedTravel') {
      // Gain some ground while the wind is gone before releasing the tether.
      yield* pilot.drag('up+right', 36);
      yield* pilot.wait(10);
      pilot.caption('Trinity is clear of the thorns');
      yield* pilot.wait(36);
      return boss()?.trinityHits === 0 && pilot.life > 0;
    }
    yield* pilot.drag('up+right', 4);
  }
  return false;
}

// SolarRoot_ApplyAnimationEvent counts Earth contacts against a dormant
// root. Once grown, the central root registers a sloped terrain cell.
// From it, the sword reaches Hresvelgr during a low pass over the arena.
export function* punishFromCentralRoot(p) {
  const central = () => p.observe().roots.find(r => r.x === 2432 && r.z === 2432);
  const boss = () => p.observe().enemies.find(e => e.kind === 'Hresvelgr');
  const root = central();
  if (!root || root.state !== 0 || !boss()) return false;
  p.caption('Use Earth to raise the central Solar Root');
  if (!(yield* p.equipLens(5)).done) return false;
  if (!(yield* p.walkTo(2688, 2432, { tolerance: 16, frames: 150 }))) return false;
  for (let i = 0; i < root.required; i++) {
    yield* p.chargeAndShoot(central(), 2, 38);
  }
  if (central()?.state !== 2) return false;
  yield* p.wait(1);
  p.caption('Climb the root and draw the sword');
  if (!(yield* p.walkTo(root.x, root.z, { tolerance: 20, frames: 80 }))) return false;
  yield* p.wait(14);
  if (p.position.y <= root.y || !(yield* p.quickChange({ gun: false })).done) return false;
  p.caption('Wait for a low pass within sword reach');
  const inReach = () => {
    const b = boss(), q = p.position;
    return b && !b.hitLock && !(b.flags & 8) && Math.abs(b.y - q.y) < 228 &&
      Math.hypot(b.x - q.x, b.z - q.z) <= 280;
  };
  const deadline = p.frame + 920;
  while (!inReach() && p.frame < deadline && p.life > 0 && boss()?.trinityHits === 0)
    yield* p.wait(4);
  if (!inReach()) return false;
  const life = boss().life;
  yield* p.strike(boss());
  const hit = boss()?.life < life && boss()?.trinityHits === 0;
  if (hit) {
    p.caption('The single swing lands. Trinity is still clear');
    yield* p.wait(15);
  }
  return hit;
}
