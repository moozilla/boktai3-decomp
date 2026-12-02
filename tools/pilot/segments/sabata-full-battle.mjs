import finish from './sabata-defeat.mjs';

export default {
  id: 'sabata-full-battle',
  title: 'Sabata - from sunlight to sword',
  save: finish.save,
  witnesses: finish.witnesses,
  clipRanges: [[2144, 2355], [2655, 2935], [4375, 4793], [4990, 5250], [5790, 5930], [6605]],
  *play(p) {
    if (!(yield* finish.play(p, { continuous: true }))) return false;
    const score = p.summary();
    return p.frame - score.start <= 5600 && p.scene === 4227 && p.story === 113 &&
      p.life === 280 && score.strikes === 11 && score.connected === 11 &&
      score.rooms.every(room => !room.damage && !room.attackAreaFrames) && !score.healingItems;
  },
};
