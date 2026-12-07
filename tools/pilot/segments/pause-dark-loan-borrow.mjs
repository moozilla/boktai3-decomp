import { gridSlot, menu, openPage, actionRow, press } from '../tactics/pause-menu.mjs';

// Bank 0042 (story 131, scene 4729) on the unchanged battery: valuable 39 opens the
// account panel (Hud_BeginRetryPanel); its second choice shows the Dark Loan display.
// Leave it once without borrowing (DarkLoan_ConfirmPreview with no adjustment), open it
// again and borrow, then cancel the account panel with B (MenuSequence_BeginAnimation6).
// Reviewed: the loan (observer dark-loan-v1: energy GameState +0x2C, balance +0x50C,
// total +0x51C) at the start and back in the field.
const g = p => p.lib.session.g;
function loan(p) {
  const gs = g(p).u32(g(p).types.globals.gGameState.addr);
  return { scene: p.scene, energy: g(p).u16(gs + 0x2c), loanBalance: g(p).s32(gs + 0x50c), loanTotal: g(p).s32(gs + 0x51c) };
}
function valuables(p) {
  const gs = g(p).u32(g(p).types.globals.gGameState.addr);
  return Array.from({ length: 4 }, (_, i) => g(p).u16(gs + 0x838 + 2 * i));
}
const trace = (p, label) => { if (process.env.SEGMENT_TRACE) console.log(label, JSON.stringify(menu(p)), JSON.stringify(loan(p))); };

function* keys(p, list) {
  for (const tok of list.split(' ')) {
    const [k, f] = tok.split(':');
    if (k === 'w') yield* p.wait(Number(f));
    else {
      yield* p.hold(k, Number(f ?? 2));
      yield* p.wait(30);
    }
  }
}

// From the field: the valuables page, use, valuable 39, confirm; the account panel.
function* openAccount(p) {
  if (!(yield* openPage(p, 2))) return false;
  if (!(yield* actionRow(p, 0))) return false;
  if (!(yield* press(p, 'a', 1, 'SceneHud_UpdateActionSelection'))) return false;
  if (!(yield* gridSlot(p, valuables(p).indexOf(39)))) return false;
  if (!(yield* press(p, 'a', 1, 'PauseMenu_OnItemUseConfirmationUpdate'))) return false;
  yield* press(p, 'a');
  yield* p.wait(120);
  return menu(p)?.callback === 'SelectionMenu_UpdateConfirmInput';
}

export default {
  id: 'pause-dark-loan-borrow',
  title: 'Pause menu - the account panel: look at the Dark Loan, borrow, then cancel',
  save: 'build/saves/0042.sav',
  rawBattery: true,
  *play(p) {
    yield* p.continueSave();
    yield* p.wait(90);
    if (p.scene !== 4729 || valuables(p).indexOf(39) < 0) return false;
    p.beginSegment();
    const start = loan(p);
    p.review('observer', { observer: 'dark-loan-v1', ...start });

    p.caption('Valuable 39: the account panel');
    if (!(yield* openAccount(p))) return false;
    trace(p, 'account');

    p.caption('Second choice: the Dark Loan, left without borrowing');
    yield* keys(p, 'down w:30 a w:120');
    trace(p, 'loan open');
    yield* keys(p, 'left up a w:120');
    trace(p, 'loan closed');
    if (!(yield* p.until(() => menu(p)?.callback === 'SelectionMenu_UpdateConfirmInput', 600))) return false;

    p.caption('Open it again and borrow');
    yield* keys(p, 'w:30 a w:120');
    trace(p, 'loan open again');
    yield* keys(p, 'down up down a left a right down left right w:120');
    trace(p, 'borrowed');
    if (loan(p).loanBalance <= start.loanBalance) return false;
    if (!(yield* p.until(() => menu(p)?.callback === 'SelectionMenu_UpdateConfirmInput', 900))) return false;

    p.caption('Cancel the account panel');
    yield* keys(p, 'w:30 b w:120');
    trace(p, 'cancelled');
    if (!(yield* p.until(() => menu(p)?.callback === 'Hud_UpdateEquipmentPrompt', 900))) return false;
    yield* p.wait(60);
    p.caption('Back in the field with the loan');
    p.review('observer', { observer: 'dark-loan-v1', ...loan(p) });
    return loan(p).loanBalance > start.loanBalance && p.scene === 4729;
  },
};
