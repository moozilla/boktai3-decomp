import { actionRow, close, gridSlot, menu, openPage, press } from '../tactics/pause-menu.mjs';

// Bank 0042 (story 131, scene 4729) on the unchanged battery: the valuables page's
// sort and swap, then valuable 39 through the use action. It opens the retry panel
// (Hud_BeginRetryPanel): the second choice shows the Dark Loan display as a child
// panel; the first one, confirmed, runs the panel's completion script, which fades
// and restores the room's entry state (the valuables swap is undone with it). Then
// the sword page's sort, swap and discard.
// Reviewed: the sword slots (observer san-miguel-storage-equipment-v1, GameState
// +0x1C0/+0x1D0/+0x2C0/+0x68) at the start and at the close in the field.
const swords = p => p.lib.bags().swords.join(',');
const g = p => p.lib.session.g;
function equipment(p) {
  const gs = g(p).u32(g(p).types.globals.gGameState.addr);
  return { scene: p.scene, carriedSlot0: g(p).u8(gs + 0x1c0), carriedSlot1: g(p).u8(gs + 0x1d0),
    storedSlot0: g(p).u8(gs + 0x2c0), equippedSlot: g(p).s16(gs + 0x68) };
}
function valuables(p) {
  const gs = g(p).u32(g(p).types.globals.gGameState.addr);
  return Array.from({ length: 4 }, (_, i) => g(p).u16(gs + 0x838 + 2 * i));
}
const w = p => p.wait(60);

export default {
  id: 'pause-swords-loan-card',
  title: 'Pause menu - valuables and the retry panel, then sort, swap and discard swords',
  save: 'build/saves/0042.sav',
  rawBattery: true,
  *play(p) {
    yield* p.continueSave();
    yield* p.wait(90);
    if (p.scene !== 4729 || swords(p) !== '3,19,11,9,14,6') return false;
    p.beginSegment();
    p.review('observer', { observer: 'san-miguel-storage-equipment-v1', ...equipment(p) });

    const initial = valuables(p).join(',');
    p.caption('Valuables: sort, then swap the two');
    if (!(yield* openPage(p, 2))) return false;
    if (!(yield* actionRow(p, 2))) return false;
    if (!(yield* press(p, 'a', 1, 'PauseMenu_OnSortConfirmationUpdate'))) return false;
    yield* press(p, 'left');
    if (!(yield* press(p, 'a', 1, 'PauseMenu_UpdateItemActions'))) return false;
    const before = valuables(p).join(',');
    if (!(yield* actionRow(p, 1))) return false;
    if (!(yield* press(p, 'a', 1, 'PauseMenu_OnSwapSelectionUpdate'))) return false;
    if (!(yield* press(p, 'a', 1, 'SceneHud_UpdateActionSwap'))) return false;
    yield* press(p, 'right');
    yield* press(p, 'a');
    yield* w(p);
    if (valuables(p).join(',') === before) return false;
    if (!(yield* press(p, 'b', 1, 'PauseMenu_UpdateItemActions'))) return false;

    p.caption('Use valuable 39: the retry panel');
    if (!(yield* actionRow(p, 0))) return false;
    if (!(yield* press(p, 'a', 1, 'SceneHud_UpdateActionSelection'))) return false;
    if (!(yield* gridSlot(p, valuables(p).indexOf(39)))) return false;
    if (!(yield* press(p, 'a', 1, 'PauseMenu_OnItemUseConfirmationUpdate'))) return false;
    yield* press(p, 'a');
    yield* w(p);
    yield* w(p);
    if (menu(p)?.callback !== 'SelectionMenu_UpdateConfirmInput') return false;

    p.caption('Second choice: the Dark Loan display');
    yield* press(p, 'down');
    yield* press(p, 'a');
    yield* w(p);
    yield* w(p);
    if (menu(p)?.callback !== 'MenuPrompt_WaitForChildPhase') return false;
    yield* press(p, 'a');
    yield* w(p);
    yield* w(p);
    yield* press(p, 'down');
    yield* w(p);
    yield* press(p, 'a');
    yield* w(p);
    yield* w(p);
    yield* press(p, 'left');
    yield* w(p);
    if (!(yield* p.until(() => menu(p)?.callback === 'SelectionMenu_UpdateConfirmInput', 600))) return false;

    p.caption('First choice, confirmed: retry the room');
    yield* w(p);
    yield* press(p, 'up');
    yield* press(p, 'a');
    yield* w(p);
    if (menu(p)?.callback !== 'SelectionMenu_ApplyConfirmedReward') return false;
    yield* press(p, 'left');
    yield* w(p);
    yield* press(p, 'a');
    if (!(yield* p.until(() => menu(p)?.callback === 'Hud_UpdateEquipmentPrompt', 900))) return false;
    yield* p.wait(60);
    if (valuables(p).join(',') !== initial) return false;

    p.caption('Open the sword page');
    if (!(yield* openPage(p, 4))) return false;
    p.caption('Sort the swords');
    if (!(yield* actionRow(p, 2))) return false;
    if (!(yield* press(p, 'a', 1, 'Hud_UpdateInventorySortConfirmation'))) return false;
    yield* press(p, 'left');
    if (!(yield* press(p, 'a', 1, 'Hud_UpdateInventoryMenuInput'))) return false;

    p.caption('Swap the first two swords');
    const pair = equipment(p);
    if (!(yield* actionRow(p, 1))) return false;
    if (!(yield* press(p, 'a', 1, 'PauseInventory_UpdateItemSwapSelection'))) return false;
    if (!(yield* press(p, 'a', 1, 'SceneHud_TickEquipmentSwap'))) return false;
    yield* press(p, 'right');
    yield* press(p, 'a');
    yield* w(p);
    if (equipment(p).carriedSlot0 !== pair.carriedSlot1 || equipment(p).carriedSlot1 !== pair.carriedSlot0) return false;
    if (!(yield* press(p, 'b', 1, 'Hud_UpdateInventoryMenuInput'))) return false;

    p.caption('Discard the second sword');
    if (!(yield* actionRow(p, 3))) return false;
    if (!(yield* press(p, 'a', 1, 'PauseInventory_UpdateItemDiscardSelection'))) return false;
    yield* press(p, 'right');
    if (!(yield* press(p, 'a', 1, 'MotionSequence_ResolveAlternateSelection'))) return false;
    yield* press(p, 'left');
    yield* press(p, 'a');
    yield* w(p);
    if (p.lib.bags().swords.includes(pair.carriedSlot0)) return false;

    if (!(yield* close(p))) return false;
    yield* p.wait(60);
    p.caption('Back in the field with the swapped swords');
    p.review('observer', { observer: 'san-miguel-storage-equipment-v1', ...equipment(p) });
    return equipment(p).carriedSlot0 === pair.carriedSlot1 && p.scene === 4729;
  },
};
