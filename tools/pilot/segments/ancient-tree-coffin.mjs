import { restOnLanding, rideWithCoffin } from '../tactics/coffin.mjs';

export default {
  id: 'ancient-tree-coffin',
  title: 'Ancient Tree - coffin crossing',
  save: 'build/saves/0024.sav',
  witnesses: [
    { name: 'coffin position', address: 0x02000488, offset: 0x50, size: 6 },
    { name: 'coffin life', address: 0x02000488, offset: 0x40c, size: 2 },
    { name: 'coffin grip', address: 0x02000488, offset: 0x3f8, size: 2 },
  ],
  *play(p) {
    yield* p.continueSave();
    yield* p.wait(20);
    if (p.scene !== 3472 || p.story !== 84) return false;
    p.beginSegment();
    const coffin = p.observe().coffin;
    if (!coffin) return false;
    p.caption('Take the coffin toward the moving floors');
    yield* p.navigate([coffin.x, coffin.z + 110], { tolerance: 35, frames: 600 });
    yield* p.face(p.observe().coffin);
    yield* p.drag(0, 3);
    if (!p.observe().coffin?.attached) return false;
    for (const destination of [3634, 3478]) {
      yield* p.dragTo('CD23', { frames: 1200 });
      if (p.scene !== destination) return false;
      yield* p.wait(24);
    }
    p.caption('Take the west landing, clear of the patrols');
    const west = yield* p.dragTo([1664, 3968], { tolerance: 32, frames: 580 });
    if (!west.reached || !(yield* rideWithCoffin(p, 0x7dd8, 'z', 3712, 2688, 'up+right', 70))) return false;
    if (!(yield* restOnLanding(p))) return false;
    p.caption('Use the freshly rested grip for the east floor');
    const east = yield* p.dragTo([2665, 1920], { tolerance: 32, frames: 480 });
    if (!east.reached || !(yield* rideWithCoffin(p, 0x7f46, 'x', 2944, 3968, 'down+right', 56))) return false;

    p.caption('Keep moving before the Lun can cluster');
    yield* p.dragTo('CD23', { frames: 550, stopIf: () => p.life < 194 || !p.observe().coffin?.attached });
    if (p.scene !== 3641) return false;
    p.caption('CD23 crossed with the coffin intact');
    yield* p.wait(45);
    const arrived = p.observe().coffin;
    return arrived?.attached && arrived.life === arrived.maxLife;
  },
};
