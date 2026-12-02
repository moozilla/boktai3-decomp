import finish from './hresvelgr-defeat.mjs';

export default {
  id: 'hresvelgr-full-battle',
  title: 'Hresvelgr - save Trinity',
  save: finish.save,
  witnesses: finish.witnesses,
  clipRanges: [
    [2408, 2748], [3300, 3674], [4510, 4630], [5188, 5380],
    [6055, 6440], [7604, 7884], [9360, 9440], [9818, 9880],
    [10116, 10182], [10415, 10540], [11890],
  ],
  *play(p) {
    if (!(yield* finish.play(p, { continuous: true }))) return false;
    const score = p.summary();
    return p.frame - score.start <= 10700 && p.scene === 3588 && p.story === 83 &&
      p.life === 145 && !score.strikes && !score.healingItems &&
      score.rooms.every(room => !room.damage && !room.attackAreaFrames);
  },
};
