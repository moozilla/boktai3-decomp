import { waitForField } from '../tactics/white-forest-merchant.mjs';

// Bank 0032 (story 110, scene 4217) on the unchanged battery. The selected action request
// (Player.actionRequest, cycled with SELECT + L) is kind 0. Pressing L in the field makes
// Player_SelectActionSequence ask Player_SelectRequestedActionMode, which answers sequence 2
// for kind 0 in the normal form: Player_UpdateBriefAction, a 15-frame step at speed 0x20 in
// the facing direction (sound 0x57D), then back to standing. Two steps, facing right then
// down. Reviewed: position and sequence (observer player-position-v1) before, between and
// after the steps.
export default {
  id: 'white-forest-quick-step',
  title: 'White Forest - the L quick step (action request kind 0)',
  save: 'build/saves/0032.sav',
  rawBattery: true,
  *play(p) {
    yield* p.continueSave();
    if (!(yield* waitForField(p, 60)) || p.scene !== 4217) return false;
    p.beginSegment();
    const g = p.lib.session.g;
    const player = () => g.$.gPlayers[0];
    const review = () => p.review('observer', { observer: 'player-position-v1', scene: p.scene,
      x: player().position.x, z: player().position.z, sequence: player().tetherMode });
    if (player().actionRequest.kind !== 0) return false;
    review();
    const start = { x: player().position.x, z: player().position.z };
    let stepped = 0;
    for (const dir of ['right', 'down']) {
      p.caption(`Face ${dir}, then L: a quick step`);
      yield* p.hold(dir, 6);
      yield* p.wait(10);
      yield* p.hold('l', 2);
      if (player().tetherMode === 2) stepped++;
      yield* p.wait(40);
      review();
    }
    const moved = Math.hypot(player().position.x - start.x, player().position.z - start.z);
    return stepped === 2 && moved > 64;
  },
};
