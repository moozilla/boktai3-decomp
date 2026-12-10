import { replayed } from '../observed.mjs';

// pilot-vanargand-defeat's pad input again (bank 0070), its first 2000 polls, sampled by an
// observer of Vanargand's action state instead of the boss projection. From poll 1890 its
// secondary phase callback runs Vanargand_UpdateMode24Transition: the action entry is consumed
// (entered 1 -> 0) and the action timer counts. Reviewed: observer vanargand-action-panel-v1 from
// Django's first poll in 6165 at every change of Vanargand's health, action words or entry flags,
// or Django's life (the timer is read in each sample but does not by itself start one; and every
// 60 polls), and at the close.
export default replayed({
  recipe: 'pilot-vanargand-defeat',
  id: 'vanargand-mode24-panel',
  title: 'Vanargand - the opening, its action panel observed',
  observer: 'vanargand-action-panel-v1',
  startScene: 6165,
  polls: 2000,
  key: f => [f.scene, f.life, f.health, f.action, f.entered],
});
