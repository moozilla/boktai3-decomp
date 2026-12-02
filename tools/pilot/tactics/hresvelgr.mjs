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
