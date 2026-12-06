import { untilControl } from '../story.mjs';

// Power-on on an erased cartridge: sensor calibration, clock, title, New
// Game, the Boktai 2 password prompt (no), name entry (default name), the
// intro narration, until Django first stands in the field with control.
export default {
  id: 'new-game',
  title: 'New Game to first control',
  unscored: true,
  *play(p) {
    p.caption('New Game');
    const ok = yield* untilControl(p, { limit: 40000 });
    return ok && Boolean(p.position);
  },
};
