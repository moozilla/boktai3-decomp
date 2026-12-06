// Bank 0072 (Worst Ending part 3): the coffin bike reaches the end of 6323,
// Django and Sabata face the Vanargand head in 6587 (story 191), and the
// countdown runs out into the end roll (6595). `tapThrough: false` is the
// control: the same boot with no input after Continue.
import { bankContinue } from './vanargand-head-chase.mjs';

export function finale({ id, tapThrough }) {
  return {
    id,
    title: 'Worst ending - the last stand against the Vanargand head',
    save: 'build/saves/0072.sav',
    rawBattery: true,
    *play(p) {
      yield* bankContinue(p);
      if (p.scene !== 6323 || p.story !== 189) return false;
      p.review('expected', { scene: 6323, story: 189 });
      for (let i = 0; i < 1500 && p.scene !== 6595; i++) {
        if (tapThrough && p.observe().dialogue.open) yield* p.tap('a', 6); else yield* p.wait(8);
      }
      console.log('end', p.frame, p.scene, p.story);
      if (p.scene !== 6595) return false;
      yield* p.wait(60);
      p.review('expected', { scene: p.scene, story: p.story });
      return true;
    },
  };
}

export default finale({ id: 'worst-ending-finale', tapThrough: true });
