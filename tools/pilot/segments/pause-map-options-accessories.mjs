import { actionRow, close, menu, openPage, press } from '../tactics/pause-menu.mjs';

// Bank 0042 (story 131, scene 4729) on the unchanged battery: the pause menu's map
// page (A held with a direction turns the floor, MapMenu_SelectDirection), the
// options page (page 7: change the first option and confirm the save), then the
// accessories page: take off one equipped accessory and swap the first two bag slots.
// Reviewed: the accessory bag (observer accessory-slots-v1, GameState +0x160) at the
// start and back in the field.
const g = p => p.lib.session.g;
function slots(p) {
  const gs = g(p).u32(g(p).types.globals.gGameState.addr);
  return Object.fromEntries(Array.from({ length: 8 }, (_, i) => [`slots${2 * i}${2 * i + 1}`, g(p).u32(gs + 0x160 + 4 * i)]));
}
const observe = p => p.review('observer', { observer: 'accessory-slots-v1', scene: p.scene, ...slots(p) });
const trace = (p, label) => { if (process.env.SEGMENT_TRACE) console.log(label, JSON.stringify(menu(p)), p.lib.bags().accessories.join(',')); };

export default {
  id: 'pause-map-options-accessories',
  title: 'Pause menu - map floors, the options page, and the accessory bag',
  save: 'build/saves/0042.sav',
  rawBattery: true,
  *play(p) {
    yield* p.continueSave();
    yield* p.wait(90);
    if (p.scene !== 4729) return false;
    p.beginSegment();
    observe(p);
    const first = slots(p).slots01;

    p.caption('Map page: turn the floor');
    if (!(yield* openPage(p, 0))) return false;
    yield* p.wait(30);
    if (menu(p)?.sub !== 'MapMenu_UpdateInput') return false;
    yield* p.hold('a+up', 30);
    yield* p.wait(30);
    yield* p.hold('a+down', 30);
    yield* p.wait(30);
    trace(p, 'map');

    p.caption('Options page: change the first option and save it');
    if (!(yield* openPage(p, 7))) return false;
    yield* p.wait(30);
    trace(p, 'options');
    yield* press(p, 'a');
    yield* press(p, 'left');
    trace(p, 'options changed');
    yield* press(p, 'a');
    yield* p.wait(60);
    trace(p, 'options saved');

    p.caption('Accessories: take one off');
    if (!(yield* openPage(p, 5))) return false;
    yield* p.wait(30);
    if (!(yield* press(p, 'a', 1, 'SceneHud_UpdateStatComparison'))) return false;
    yield* press(p, 'left');
    yield* press(p, 'a');
    yield* p.wait(30);
    trace(p, 'unequipped');
    yield* press(p, 'b');
    trace(p, 'back');

    p.caption('Accessories: swap the first two');
    if (!(yield* actionRow(p, 1))) return false;
    yield* press(p, 'a');
    trace(p, 'swap 1');
    yield* press(p, 'a');
    trace(p, 'swap 2');
    yield* press(p, 'right');
    yield* press(p, 'a');
    yield* p.wait(40);
    trace(p, 'swapped');
    if (slots(p).slots01 === first) return false;

    if (!(yield* close(p))) return false;
    yield* p.wait(60);
    p.caption('Back in the field');
    observe(p);
    return slots(p).slots01 !== first && p.scene === 4729;
  },
};
