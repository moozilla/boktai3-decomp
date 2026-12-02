import deck from './nidhoggr-deck-defeat.mjs';
import interior from './nidhoggr-duel.mjs';

export default {
  id: 'nidhoggr-full-battle',
  title: 'Nidhoggr - from the deck to the final duel',
  save: deck.save,
  witnesses: [...deck.witnesses, ...interior.witnesses],
  clipRanges: [[1994, 2486], [3560, 4238], [4800, 5896], [8464]],
  *play(p) {
    if (!(yield* deck.play(p, { continuous: true }))) return false;
    const deadline = p.frame + 2800;
    const ready = () => {
      const state = p.observe();
      return state.scene === 4915 && state.story === 144 &&
        state.player && !(state.player.flags & 0x40000) &&
        state.enemies.some(enemy => enemy.form === 'interior' && enemy.life === 1198);
    };
    p.caption('Follow Nidhoggr inside and wait until Django can move');
    while (p.frame < deadline && !ready()) {
      if (p.life !== 320) return false;
      if (p.observe().dialogue.open) yield* p.tap('a', 12);
      else yield* p.wait(10);
    }
    if (!ready() || !(yield* interior.play(p, { continuous: true }))) return false;
    const score = p.summary();
    return p.frame - score.start <= 7600 && p.scene === 4859 && p.story === 145 &&
      p.life === 320 && score.strikes === 41 && score.connected === 41 &&
      score.rooms.every(room => !room.damage) && !score.healingItems;
  },
};
