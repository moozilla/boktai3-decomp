import { advance } from '../story.mjs';

// Sealed Prison from the first room (2698, story 2) to the level-up lesson
// (story 14, scene 2744; bank 0003 marks the same place).
export default {
  id: 'sealed-prison-entry',
  title: 'Sealed Prison: first rooms to story 14',
  *play(p) {
    p.beginSegment();
    p.caption('Sealed Prison');
    return yield* advance(p, { goal: q => q.story >= 14, log: e => process.stderr.write(JSON.stringify({ f: p.frame, ...e }) + '\n') });
  },
};
