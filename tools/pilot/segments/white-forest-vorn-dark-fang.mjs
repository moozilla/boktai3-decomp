import { toward } from '../pilot.mjs';
import { lookaheadFight } from '../tactics/lookahead.mjs';
import { fangOptions, transformWhenSafe } from '../tactics/dark-trance.mjs';
import { waitForField } from '../tactics/white-forest-merchant.mjs';

// Bank 0034 (story 114, White Forest after Sabata) on the unchanged battery, trance gauge full
// (GameState +0x608 = 1000). Route 4025 CD23 -> 4031 CD23 -> 4036 CD23 -> 4043, the room of a
// Vorn (proc 1529, "black wings", spawned with M=512, i.e. motion flag 0x200).
// Predicted from the code:
// * Vorn_Init registers a Vorn with motion flag 0x200 as a grab target
//   (TargetRegistry_RegisterActor(..., SceneActorReaction_SetMotionMode)).
// * Dark Fang (B as Black Django, Player_UpdateGrabMotion) calls that callback through
//   PlayerGrab_Hit: mode 0 on the bite, so SceneActorReaction_SetMotionMode installs
//   group->heldControl (the default SceneActorReaction_BeginReactionSound, sound 459 for
//   category 25); mode 1 on the release installs group->releaseControl
//   (Vorn_ResumeReactionRoute, which asks Vorn_HasActiveResponse).
// No sword hit or gun shot reaches SetMotionMode. In bank 0029 (before Sabata) Select+L never
// leaves ability 0, so Dark Trance is not available there.
// Reviewed: the Vorn's room-actor row before the bites and at the close.
function registeredLife(p, address) {
  let node = p.u32('gSceneActorRegistryNode');
  for (let n = 0; node && n < 64; n++) {
    const actor = p.u32(node + 4);
    if (!actor) break;
    if (actor === address) return p.read(address, 'struct RoomActor').health;
    node = p.u32(node);
  }
  return null;
}

// Dark Fang with a single bite: B once, then no input until the grab motion (mode 12) ends.
function* singleFang(p, key) {
  yield* p.hold(key, 1);
  yield* p.hold('b', 2);
  for (let i = 0; i < 30 && p.observe().player?.mode === 12; i++) yield* p.wait(6);
}

// One press on the ice, then wait until Django stops sliding.
function* slide(p, key) {
  yield* p.hold(key, 10);
  let last = null;
  for (let i = 0; i < 60; i++) {
    yield* p.wait(4);
    const now = p.position && `${p.position.x},${p.position.z}`;
    if (now === last) break;
    last = now;
  }
}

function* cross(p, door, scene) {
  yield* p.navigate(door, { frames: 1500, eventWait: 40, allowPush: true, allowBreak: true });
  yield* waitForField(p, 25);
  return p.scene === scene;
}

export default {
  id: 'white-forest-vorn-dark-fang',
  title: 'White Forest 4043 - Dark Fang bites on a Vorn (grab and release)',
  save: 'build/saves/0034.sav',
  rawBattery: true,
  *play(p) {
    yield* p.continueSave();
    if (!(yield* waitForField(p, 60)) || p.scene !== 4025 || p.story !== 114) return false;
    p.beginSegment();
    for (const [door, scene] of [['CD23', 4031], ['CD23', 4036]]) {
      p.caption(`To ${scene}`);
      if (!(yield* cross(p, door, scene))) return false;
    }
    // 4036 is a slippery floor (hint 1697): each press slides Django to the next wall. From
    // the entrance cell (5,9) the slides end at (5,8), (7,8), (7,6), then east along row 6
    // to the CD23 door cell.
    p.caption('Slippery floor: slide wall to wall to CD23');
    for (const key of ['up', 'left', 'up+right', 'down+right', 'up+right', 'down+right', 'up+right', 'down+right'])
      yield* slide(p, key);
    yield* p.hold('down+right', 60);
    yield* waitForField(p, 25);
    if (p.scene !== 4043) return false;
    const room = 4043;
    const all = () => p.observe().enemies.filter(enemy => enemy.kind === 'Vorn');
    const first = all()[0];
    if (!first) return false;
    const address = first.id;
    const vorn = () => all().find(e => e.id === address) ?? null;
    const row = { type: p.u16(address + 0x98) & 0xff, id: p.u32(address + 0x50) };
    const review = life => p.review('actor', { scene: room, playerLife: p.life,
      roomActor: life === null ? { ...row, absent: true } : { ...row, hp: life } });
    const start = first.life;
    review(start);
    p.beginFight('Vorn in 4043, Dark Fang');
    p.caption('Transform into Black Django when nothing can land');
    if (!(yield* transformWhenSafe(p))) { p.endFight(false); return false; }
    p.caption('Bite only when a trial lands and nothing lands back');
    // One bite per Dark Fang (no repeat taps), so the Vorn outlives the bite and Django lets go:
    // the release is PlayerGrab_Hit mode 1 (releaseControl), which a killing bite skips.
    const fight = yield* lookaheadFight(p, { ...fangOptions, attack: singleFang, target: () => vorn(),
      frames: 1500, horizon: 60,
      done: () => !vorn() || vorn().life <= 0 || vorn().life < start && p.summary().connected >= 2,
      effect: () => vorn()?.life ?? 0,
      approach: q => { const t = vorn(); return t && Math.hypot(t.x - q.position.x, t.z - q.position.z) > 200 ? toward(q.position, t) : null; } });
    yield* p.wait(60);
    const end = vorn();
    p.endFight(Boolean(fight.done));
    if (!fight.done || (end && end.life >= start) || p.life <= 0) return false;
    review(registeredLife(p, address));
    return true;
  },
};
