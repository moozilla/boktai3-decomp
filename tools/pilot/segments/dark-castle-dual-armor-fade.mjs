import { replayed } from '../observed.mjs';

// pilot-dark-castle-dual-armor-break's pad input again (bank 0062), sampled by an observer of the
// Armor's palette controller instead of the actor reviews. (The segment itself no longer plays the
// same way: on the current tactics its take touches an attack area for one frame.) Broken, the
// kind 12 Armor runs the white fade (behavior 41, Armor_UpdateWhiteFadeSequence): after action
// 0x31 it starts the slow fade (Armor_StartSlowWhiteFade -> ArmorPalette_BeginEffect with
// ActorPalette_FadeWhite), which blends its working palette banks toward white over 16 frames.
// Reviewed: observer armor-palette-v1 from Django's first poll in 5931 at every change of the
// behavior, its phase or the palette controller's update, timer, banks or colors (and every 60
// polls), and at the close.
export default replayed({
  recipe: 'pilot-dark-castle-dual-armor-break',
  id: 'dark-castle-dual-armor-fade',
  title: 'Dark Castle - Dual Armor broken: the white fade observed',
  observer: 'armor-palette-v1',
  startScene: 5931,
  done: p => p.scene === 5846 && !p.tasks().some(t => !t.dead && t.update === 'Armor_Update'),
});
