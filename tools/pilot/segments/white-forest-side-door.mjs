// Lane 6 first attempt from the snow shelf. Lock the objective to CD24
// and the loaded equipment before walking the two observed clear lanes.
export default {
  id: 'white-forest-side-door',
  title: 'White Forest side door - first attempt',
  save: 'build/saves/0032.sav',
  *play(p) {
    yield* p.continueSave();
    yield* p.wait(25);
    yield* p.navigate('CD22', { frames: 420, eventWait: 30, depth: 4, beam: 3 });
    if (p.scene !== 4192) return false;
    yield* p.wait(32);
    const player = p.status().player;
    if (p.story !== 110 || player?.weapon.sword !== 10 || player.weapon.lens !== 3) return false;
    const start = p.frame;
    p.beginSegment();
    p.caption('First attempt - take the flat shelf to the side door');
    if (!(yield* p.walkTo(1920, 896, { frames: 60, tolerance: 15 }))) return false;
    p.caption('Follow the snow shelf west to CD24');
    yield* p.walkTo(384, 896, { frames: 220, tolerance: 20 });
    if (!(yield* p.until(() => p.scene === 4205, 55))) return false;
    yield* p.wait(34);
    return p.scene === 4205 && p.frame - start <= 540 && Boolean(p.status().player);
  },
};
