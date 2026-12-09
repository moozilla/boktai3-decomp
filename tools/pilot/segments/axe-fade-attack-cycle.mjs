import fs from 'node:fs';

// Bank 0029 (story 95) on the unchanged battery: axe-3998-sword-and-orbit's controller movie
// into scene 3998, as axe-3998-fight replays it. There the Axe (the room's only registry entry)
// picks its fade-out attack (behavior 0, Axe_UpdateFadeOutPhase) instead of the charge
// (behavior 2) when it reaches the player with the player due west of it: Axe_PickAttack takes
// behavior 0 for a heading within 0x29 of 0xA0. So go round by the west wall, come along the
// Axe's row from the west toward it. The fade-out ends in the collapse and relocation;
// behavior 1 (ActorGroup_ResetActivePhase) waits for that step and resets the Axe to its
// pursuit (behavior 3), so it comes back for the player.
// The recipe closes once it has come 96 units back toward the player.
// Reviewed: observer registry-actor-phase-v1 (the Axe's behavior, position and health, and the
// player's life) on entry, at each phase change and at the close.
const movie = JSON.parse(fs.readFileSync(new URL('../../portcov/recipes/axe-3998-sword-and-orbit.json', import.meta.url)));
const ROOM = 3998;

export default {
  id: 'axe-fade-attack-cycle',
  title: 'Axe in 3998 - the fade-out attack, the relocation and the pursuit again',
  save: 'build/saves/0029.sav',
  rawBattery: true,
  *play(p) {
    for (const [mask, count] of movie.keyRuns) {
      yield* p.hold(mask, count);
      if (p.scene === ROOM && p.position) break;
    }
    yield* p.wait(30);
    if (p.scene !== ROOM) return false;
    const actor = () => p.u32(p.u32('gSceneActorRegistryNode') + 4);
    const axe = actor();
    const enemy = p.observe().enemies.find(e => e.kind === 'Axe');
    if (!enemy || enemy.id !== axe) return false;
    const behavior = () => p.u16(axe + 0x2aa) & 0xff;
    // The observer reads at the input poll, before that frame's actor update: the state after
    // this frame is what the next poll sees.
    function* sample() {
      const fields = { observer: 'registry-actor-phase-v1', scene: p.scene, playerLife: p.life,
        actorBehavior: behavior(), actorX: p.u16(axe + 0x5c), actorZ: p.u16(axe + 0x60), actorHealth: p.u16(axe + 0x9c) };
      const tick = p.tick;
      yield* p.until(() => p.tick > tick, 10);
      p.review('observer', fields);
    }
    yield* sample();
    p.beginSegment();

    p.caption('Round by the west wall, out of the Axe\'s reach');
    for (const [x, z] of [[896, 1850], [640, 1850], [640, 1408]])
      if (!(yield* p.walkTo(x, z, { frames: 600, tolerance: 20 }))) return false;
    p.caption('Come along its row from the west: it fades out to strike');
    yield* p.walkTo(1100, 1408, { frames: 240, tolerance: 20, stop: () => behavior() === 0 });
    if (behavior() !== 0) return false;
    yield* sample();
    if (!(yield* p.until(() => behavior() === 1, 240))) return false;
    yield* sample();
    p.caption('It relocates, then resets to the pursuit');
    if (!(yield* p.until(() => behavior() === 3, 300))) return false;
    yield* sample();
    p.caption('It comes for Django again');
    const [x0, z0] = [p.u16(axe + 0x5c), p.u16(axe + 0x60)];
    const life = p.life;
    if (!(yield* p.until(() => Math.hypot(p.u16(axe + 0x5c) - x0, p.u16(axe + 0x60) - z0) >= 96, 120))) return false;
    if (p.life !== life) return false;
    yield* sample();
    return true;
  },
};
