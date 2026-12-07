import { actionRow, close, gridSlot, itemSlots, menu, openPage, press } from '../tactics/pause-menu.mjs';

// Bank 0042 (story 131, scene 4729) on the unchanged battery: the item page's
// sort, swap and discard actions, one timed item (19) through the use action,
// then item 26, which ends the menu with a script that takes Django out of the
// dungeon. The closing review is that destination scene with Django in control.
const bags = p => p.lib.bags().items.join(',');

export default {
  id: 'pause-items-escape',
  title: 'Pause menu - sort, swap and discard items, then leave with an escape item',
  save: 'build/saves/0042.sav',
  rawBattery: true,
  *play(p) {
    yield* p.continueSave();
    yield* p.wait(90);
    if (p.scene !== 4729 || bags(p) !== '3,3,4,4,4,4,15,19,19,20,20,22,22,25,25,26') return false;
    p.beginSegment();
    p.review('expected', { scene: 4729, story: p.story, playerLife: p.life });
    p.caption('Open the item page');
    if (!(yield* openPage(p, 1))) return false;

    p.caption('Sort the items');
    if (!(yield* actionRow(p, 2))) return false;
    if (!(yield* press(p, 'a', 1, 'PauseMenu_OnSortConfirmationUpdate'))) return false;
    yield* press(p, 'left');
    if (!(yield* press(p, 'a', 1, 'PauseMenu_UpdateItemActions'))) return false;

    p.caption('Swap the first item with the seventh');
    if (!(yield* actionRow(p, 1))) return false;
    if (!(yield* press(p, 'a', 1, 'PauseMenu_OnSwapSelectionUpdate'))) return false;
    if (!(yield* press(p, 'a', 1, 'SceneHud_UpdateActionSwap'))) return false;
    if (!(yield* gridSlot(p, 6))) return false;
    yield* press(p, 'a');
    yield* p.wait(40);
    if (p.lib.bags().items[0] !== 15) return false;
    if (!(yield* press(p, 'b', 1, 'PauseMenu_UpdateItemActions'))) return false;

    p.caption('Discard the second item');
    if (!(yield* actionRow(p, 3))) return false;
    if (!(yield* press(p, 'a', 1, 'PauseMenu_OnItemUseSelectionUpdate'))) return false;
    if (!(yield* gridSlot(p, 1))) return false;
    if (!(yield* press(p, 'a', 1, 'SceneHud_ResolveActionConfirmation'))) return false;
    yield* press(p, 'left');
    yield* press(p, 'a');
    yield* p.wait(40);
    if (p.lib.bags().items.length !== 15) return false;
    if (!(yield* press(p, 'b', 1, 'PauseMenu_UpdateItemActions'))) return false;

    p.caption('Use a timed item (19)');
    if (!(yield* actionRow(p, 0))) return false;
    if (!(yield* press(p, 'a', 1, 'SceneHud_UpdateActionSelection'))) return false;
    const timed = itemSlots(p).indexOf(19);
    if (!(yield* gridSlot(p, timed))) return false;
    if (!(yield* press(p, 'a', 1, 'PauseMenu_OnItemUseConfirmationUpdate'))) return false;
    yield* press(p, 'a');
    yield* p.wait(60);
    if (p.lib.bags().items.filter(i => i === 19).length !== 1) return false;
    if (menu(p)?.callback !== 'Hud_UpdateEquipmentPrompt' && !(yield* close(p))) return false;

    p.caption('Use the escape item (26)');
    if (!(yield* openPage(p, 1))) return false;
    if (!(yield* actionRow(p, 0))) return false;
    if (!(yield* press(p, 'a', 1, 'SceneHud_UpdateActionSelection'))) return false;
    const escape = itemSlots(p).indexOf(26);
    if (!(yield* gridSlot(p, escape))) return false;
    if (!(yield* press(p, 'a', 1, 'PauseMenu_OnItemUseConfirmationUpdate'))) return false;
    yield* press(p, 'a');
    const left = yield* p.until(() => p.scene !== 4729 && p.position, 1800);
    if (!left) return false;
    yield* p.wait(120);
    p.caption(`Django is in scene ${p.scene}`);
    p.review('expected', { scene: p.scene, story: p.story, playerLife: p.life });
    return p.lib.bags().items.includes(26) === false;
  },
};
