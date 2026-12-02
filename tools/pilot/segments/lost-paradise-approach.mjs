function* waitForField(p, steps) {
  for (let i = 0; i < steps; i++) {
    const room = p.observe();
    if (room.player?.x && !(room.player.flags & 0x40000) && !room.dialogue.open) return true;
    if (room.dialogue.open || !room.player?.x) yield* p.tap('a', 16);
    else yield* p.wait(16);
  }
  return false;
}

export default {
  id: 'lost-paradise-approach',
  title: 'Lost Paradise - approach Vanargand',
  save: 'build/saves/0069.sav',
  clipRanges: [[1776, 2050], [3594, 3688], [3722, 3820], [4769, 4970], [5080]],
  witnesses: [
    { name: 'Vanargand entrance life', address: 0x02000250, offset: 0x94, size: 2 },
    { name: 'Vanargand entrance state', address: 0x02000250, offset: 0xab, size: 1 },
    { name: 'Vanargand entrance mode', address: 0x02000250, offset: 0x5c2, size: 2 },
  ],
  *play(p) {
    yield* p.continueSave();
    if (!(yield* waitForField(p, 60)) || p.scene !== 6138 || p.story !== 184 || p.life !== 460) return false;
    p.beginSegment();
    const cross = function* (door, scene) {
      const route = yield* p.navigate(door, { frames: 450, eventWait: 40 });
      return route.reached && p.scene === scene;
    };
    p.caption('Leave the high gate by the outer ramp');
    // The first pass through CCBB starts a scene event before CD23 opens.
    yield* p.navigate('CD23', { frames: 450, eventWait: 40 });
    if (!(yield* waitForField(p, 100)) || p.scene !== 6138 || p.story !== 185) return false;
    p.caption('The lower gate is open. Follow the bridge');
    if (!(yield* cross('CD23', 6142)) || !(yield* waitForField(p, 25))) return false;
    p.caption('Stay in the center of the long bridge');
    yield* p.hold('up+right', 600);
    if (!(yield* cross('CD23', 6147)) || !(yield* waitForField(p, 25))) return false;
    p.caption('Take the outer walkway around the red hall');
    if (!(yield* cross('CD42', 6160))) return false;
    p.caption('Step through the portal and descend');
    const landed = yield* p.until(() => p.position?.y === 256 && p.observe().enemies.some(e =>
      e.kind === 'Vanargand' && e.mode === 0 && e.life === 1000), 180);
    if (!landed) return false;
    yield* p.wait(72);
    const score = p.summary();
    return p.scene === 6160 && p.story === 185 && p.position?.y === 256 && p.life === 460 &&
      !score.strikes && !score.healingItems && score.rooms.every(room => !room.damage && !room.attackAreaFrames);
  },
};
