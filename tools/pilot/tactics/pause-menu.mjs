// Pause menu play by its own state: each key is one new press (the pages read
// gPadState[1]), then a rest long enough for the page's animation, and the
// page's step callback (+0xA54, `menuState().sub`) or top callback must then be
// the one the decompiled page code installs for that key. Page numbers and the
// action column (0 use, 1 swap, 2 sort, 3 discard on the item, valuables and
// sword pages) are notes/staged-frontier-9_2026-12-06.md "Pause menu".

const rest = key => (['l', 'r', 'a', 'b', 'start'].includes(key) ? 40 : 14);

export function menu(p) {
  return p.lib.menuState();
}

// Press KEY (COUNT times) and report whether the page then shows STEP, a callback
// name that must match either the page step or the top callback.
export function* press(p, key, count = 1, step = null) {
  for (let i = 0; i < count; i++) {
    yield* p.hold(key, 2);
    yield* p.wait(rest(key));
  }
  if (!step) return true;
  const m = menu(p);
  return Boolean(m) && (m.sub === step || m.callback === step);
}

// Open the pause menu from the field (START is ignored during some field
// actions: try again after a short rest) and turn to PAGE with L/R.
export function* openPage(p, page) {
  const field = menu(p)?.callback;
  for (let i = 0; i < 5 && menu(p)?.callback === field; i++) {
    yield* p.wait(16);
    yield* press(p, 'start');
    yield* p.wait(20);
  }
  for (let i = 0; i < 8 && menu(p) && menu(p).page !== page; i++)
    yield* press(p, menu(p).page > page ? 'l' : 'r');
  return menu(p)?.page === page && menu(p)?.callback === 'SceneHud_UpdatePageInput';
}

// Move the action column cursor (grid byte 2) to ROW by presses down.
export function* actionRow(p, row) {
  for (let i = 0; i < 4 && menu(p)?.grid[2] !== row; i++) yield* press(p, 'down');
  return menu(p)?.grid[2] === row;
}

// Move a 4-column grid cursor from slot 0 to SLOT.
export function* gridSlot(p, slot) {
  yield* press(p, 'down', Math.floor(slot / 4));
  yield* press(p, 'right', slot % 4);
  return menu(p)?.grid[3] === slot;
}

// Close the menu with B until the field HUD runs again.
export function* close(p, field = 'Hud_UpdateEquipmentPrompt') {
  for (let i = 0; i < 6 && menu(p)?.callback !== field; i++) yield* press(p, 'b');
  yield* p.wait(30);
  return menu(p)?.callback === field;
}

// The 16 consumable item slots as stored (GameState +0xA0, 0xFFFF empty), with the
// empty slots kept so that a slot index is a grid position.
export function itemSlots(p) {
  const g = p.lib.session.g, gs = g.u32(g.types.globals.gGameState.addr);
  return Array.from({ length: 16 }, (_, i) => g.u16(gs + 0xa0 + 2 * i));
}
