import { firstGust } from '../tactics/hresvelgr.mjs';

export default {
  id: 'hresvelgr-first-gust',
  title: 'Hresvelgr - first gust',
  save: 'build/saves/0023.sav',
  witnesses: [
    { name: 'Hresvelgr life', address: 0x020005ac, offset: 0x94, size: 2 },
    { name: 'Trinity position', address: 0x02000488, offset: 0x50, size: 6 },
    { name: 'Trinity thorn hits', address: 0x02000700, offset: 0x89, size: 1 },
    { name: 'directional force angle', address: 0x0200053c, size: 2 },
    { name: 'directional force magnitude', address: 0x02000550, size: 2 },
  ],
  *play(pilot, { continuous = false } = {}) {
    yield* pilot.continueSave();
    if (pilot.scene !== 3588 || pilot.story !== 82) return false;
    // Let both engines finish the sensor conversion during the opening wait.
    if (continuous) pilot.setSun(64);
    pilot.beginSegment();
    pilot.beginFight('Hresvelgr - first gust');
    pilot.caption('Wait for Hresvelgr to settle on the far side');
    if (continuous) {
      yield* pilot.wait(80);
      if (pilot.status().player?.sun !== 10 || pilot.life !== 145) return false;
    }
    const saved = yield* firstGust(pilot);
    pilot.endFight(saved);
    return saved;
  },
};
