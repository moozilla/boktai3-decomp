// Menu skills for the autopilot (an agent library script: `g`, `$`, `print` in
// scope, skills go on `exports`; see port/agent/README.md "Library").
//
// Every menu is a scheduler task whose struct starts with the task header, so the
// task's address is a typed view of the menu. Each entry below reads that view and
// follows the menu's own update function in src/ to decide the next key; no fixed
// input sequences. `yield* menuStep(policy)` handles whichever known menu is active
// and returns what it did; `activeMenu()` names it.
//
// Policy (all optional): { password: 'no' | 'yes', region: index, name: null }.
// name null keeps the game's default name (an empty name falls back to it).

const KEY = { a: 1, b: 2, select: 4, start: 8, right: 16, left: 32, up: 64, down: 128, r: 256, l: 512 };

// update function -> { struct, ready(view): accepts input now, decide(view, policy): key name }
const MENUS = {
  // src/system/solar/solar_calibration_menu.c: state 0 confirms with A once timer > 30.
  SolarCalibration_Update: {
    struct: 'struct SolarCalibrationMenu',
    ready: (v) => v.state === 0 && v.timer > 30,
    decide: () => 'a',
  },
  // src/ui/title/date_menu.c: state 0; START sets the clock to the shown date.
  DateMenu_Update: {
    struct: 'struct DateMenu',
    ready: (v) => v.state === 0,
    decide: () => 'start',
  },
  // src/system/clock/region_menu.c: state 0; A picks the highlighted region (up/down move it).
  Time_HandleRegionKeypad: {
    struct: 'struct RegionMenu',
    ready: (v) => v.state === 0,
    decide: (v, p) => (p.region === undefined || p.region === v.selected ? 'a' : p.region < v.selected ? 'up' : 'down'),
  },
  // src/effects/screen/presentation/timed_presentation.c (title logo, notices): state 0; A skips once
  // timer > 1 << minShift (and the heap guard holds); otherwise it times out.
  TimedPresentation_Update: {
    struct: 'struct TimedPresentation',
    ready: (v) => v.state === 0 && v.timer > (1 << v.minShift) + 1 && $.gHeapEndGuard === 0x516B92EE,
    decide: () => 'a',
  },
  // src/ui/title/TitleDisplay_Update.c, the title screen. Its struct Display is local to that
  // file (not in types.json), so `view` is a raw-offset reader of the same layout.
  // States 1 and 5 skip the logo animation with A (after 10 frames / once), state 6
  // is PRESS START (A or START once timer > 1 << fadeShift), state 8 the menu
  // (left/right, A or START picks selection; 0 = start the game).
  TitleDisplay_Update: {
    struct: null,
    view: (a) => ({ get selection() { return g.u32(a + 0x724) | 0; }, get count() { return g.u32(a + 0x728) | 0; },
      get state() { return g.u32(a + 0x72c); }, get fadeShift() { return g.u32(a + 0x738) | 0; },
      get stateTimer() { return g.u32(a + 0x748) | 0; }, get timer() { return g.u32(a + 0x754) | 0; },
      get skipped() { return g.u32(a + 0x764) | 0; } }),
    ready: (v) => (v.state === 1 && v.stateTimer > 10) || (v.state === 5 && !v.skipped) ||
      ((v.state === 6 || v.state === 8) && v.timer >= (1 << v.fadeShift) + 1),
    decide: (v, p) => {
      if (v.state !== 8) return 'a';
      const want = p.title ?? 0;
      return v.selection === want ? 'a' : 'right';
    },
  },
  // src/ui/title/game_start.c: state 0; selection 0 = continue the save, 1 = start from the
  // beginning; A runs it. Up/down only move when gGameState->flag86E (a save exists).
  GameStart_Update: {
    struct: 'struct GameStart',
    ready: (v) => v.state === 0,
    decide: (v, p) => {
      const want = (p.gameStart ?? 'new') === 'continue' ? 0 : 1;
      const canMove = (g.s16($.gGameState.$addr + 0x86e)) !== 0;
      return v.selection === want || !canMove ? 'a' : 'down';
    },
  },
  // src/ui/dialogue/screen_message.c: state 0; with choices, selection 0 = yes, 1 = no;
  // left/right toggle, A answers. The one before name entry asks for a Boktai 2 password.
  ScreenMessage_Update: {
    struct: 'struct ScreenMessage',
    ready: (v) => v.state === 0,
    decide: (v, p) => {
      if (!$.gScreenParams.showChoices) return 'a';
      const want = (p.password ?? 'no') === 'yes' ? 0 : 1;
      return v.selection === want ? 'a' : want === 0 ? 'left' : 'right';
    },
  },
  // src/ui/title/name_entry.c: state 0; START jumps the cursor to the end key (0x56), A or
  // START there confirms; a blank name becomes the default.
  NameEntry_Update: {
    struct: 'struct NameEntryTask',
    ready: (v) => v.state === 0,
    decide: (v) => (v.selection === 0x56 ? 'a' : 'start'),
  },
};
exports.MENUS = MENUS;

// The known menu whose task is alive: { name, task, view } or null.
exports.activeMenu = () => {
  for (const t of exports.tasks()) {
    if (t.dead) continue;
    const spec = t.update === 'GameOver_OnUpdate' ? exports.gameOverMenu : MENUS[t.update];
    if (!spec) continue;
    const task = Number(t.task), view = spec.struct ? g.at(task, spec.struct) : spec.view(task);
    if (spec.active && !spec.active(view)) continue;
    return { name: t.update, task, id: t.id, view, spec };
  }
  return null;
};

function alive(m) {
  return exports.tasks().some((t) => !t.dead && Number(t.task) === m.task && t.id === m.id && t.update === m.name) &&
    (!m.spec.active || m.spec.active(m.view));
}

// Drive the active menu until its task ends. Presses one key for one frame, then
// releases (the menus read new presses, gPadState[1]). A key goes in only after the
// menu has been ready for `slack` frames. Each key records `calls`: how many times
// the menu's update function had run for this task, which is what a replay on the
// original ROM syncs to (hardware has lag frames in which the update does not run;
// the port has none). Returns { menu, update (ROM address), task, keys: [{key, at,
// calls}], frames, done }, or null when no known menu is active.
exports.menuStep = function* (policy = {}, max = 1800, slack = 2) {
  const m = exports.activeMenu();
  if (!m) return null;
  const spec = m.spec, start = g.frameNo, keys = [];
  let calls = 0, readyFor = 0;
  const hook = g.on(m.name, (args) => { if ((args[0] >>> 0) === m.task) calls++; });
  try {
    while (alive(m) && g.frameNo - start < max) {
      if (spec.ready(m.view)) {
        if (++readyFor > slack) {
          const k = spec.decide(m.view, policy);
          keys.push({ key: k, at: g.frameNo - start, calls });
          yield g.press(KEY[k], 1);
          readyFor = 0;
        }
      } else readyFor = 0;
      yield g.press(0, 1);
    }
  } finally { g.off(hook); }
  return { menu: m.name, update: g.addr(m.name) & ~1, task: m.task, keys, frames: g.frameNo - start, done: !alive(m) };
};

// Level-up points (src/ui/pause/status/status_options.c): GameState +0x42 holds the
// unspent ones. The status page opens on Presentation_UpdateAllocationSelection while
// any are left; up/down pick the row (0..2, the baseStats index), right adds a point to
// it, A asks to commit (MenuSelection_ProcessConfirmation: binaryChoice 1 is yes, left
// sets it) and Presentation_CommitListValues adds them to baseStats. Row 0 is life
// (Player_GetMaxLife: ten a point), row 1 energy, row 2 strength (the attack power
// Player_CalculateActionStat scales). ROWS: the rows to raise, each point to the
// lowest of them (life and strength by default: the boss fights need both).
exports.statPoints = () => {
  const p = g.s16($.gGameState.$addr + 0x42);
  return p > 0 && p <= 196 ? p : 0;
};
exports.spendStatPoints = function* (rows = [2, 0]) {
  const gs = $.gGameState.$addr, start = g.frameNo, points = exports.statPoints();
  if (!points) return null;
  const base = () => [0, 1, 2].map((i) => g.s16(gs + 0x18 + i * 2));
  const before = base(), plan = [0, 0, 0];
  for (let n = 0; n < points; n++) {
    const row = rows.reduce((a, b) => (before[b] + plan[b] < before[a] + plan[a] ? b : a));
    if (before[row] + plan[row] >= 99) break;
    plan[row]++;
  }
  const fieldCb = exports.menuState()?.callback;
  const sub = () => exports.menuState()?.sub;
  const hud = () => g.at(exports.hudTask(), 'struct SceneHudState');
  yield g.press('start', 2); yield g.press(0, 60);
  for (let i = 0; i < 4 && !(exports.menuState() && exports.menuState().callback !== fieldCb); i++) { yield g.press(0, 16); yield g.press('start', 2); yield g.press(0, 60); }
  for (let i = 0; i < 8 && exports.menuState() && sub() !== 'Presentation_UpdateAllocationSelection'; i++) { yield g.press('r', 2); yield g.press(0, 40); }
  let reason = sub() === 'Presentation_UpdateAllocationSelection' ? null : 'no status page';
  if (!reason) {
    for (const row of [0, 1, 2]) {
      if (!plan[row]) continue;
      for (let i = 0; i < 4 && hud().rowIndex !== row; i++) { yield g.press(hud().rowIndex > row ? 'up' : 'down', 2); yield g.press(0, 10); }
      for (let i = 0; i < plan[row] && hud().entryCount > 0; i++) {
        const left = hud().entryCount;
        yield g.press('right', 2); yield g.press(0, 6);
        if (hud().entryCount === left) break;
      }
    }
    yield g.press('a', 2); yield g.press(0, 20);
    if (sub() === 'MenuSelection_ProcessConfirmation') {
      if (!hud().binaryChoice) { yield g.press('left', 2); yield g.press(0, 10); }
      yield g.press('a', 2); yield g.press(0, 30);
    }
    if (base().join() === before.join()) reason = 'not committed';
  }
  for (let i = 0; i < 12 && exports.menuState() && exports.menuState().callback !== fieldCb; i++) { yield g.press('b', 2); yield g.press(0, 30); }
  if (exports.menuState() && exports.menuState().callback !== fieldCb) { yield g.press('start', 2); yield g.press(0, 40); }
  return { done: base().join() !== before.join(), points, spent: points - exports.statPoints(), stats: base(), lifeMax: g.s16(gs + 0x2a), reason, frames: g.frameNo - start };
};

// Accessories (GameState +0x58: four equipped slots, each an index into the accessory
// list at +0x160, -1 empty): equip one more at a time from the equipment page by menu
// search while one raises the equipped count and lowers neither life nor energy maximum.
exports.equipAccessories = function* (opts = {}) {
  const gs = $.gGameState.$addr, p = $.gPlayers[0], start = g.frameNo;
  if (!p) return null;
  const worn = () => [0, 1, 2, 3].filter((i) => g.s16(gs + 0x58 + i * 2) >= 0).length;
  const before = { worn: worn(), life: p.maximumStatA, energy: p.maximumStatB };
  for (let i = 0; i < 4 && worn() < Math.min(4, exports.bags().accessories.length); i++) {
    const n = worn(), life = p.maximumStatA, energy = p.maximumStatB;
    const m = yield* exports.menuSearch(() => worn() > n && p.maximumStatA >= life && p.maximumStatB >= energy, { page: 4, max: opts.max ?? 300 });
    if (!m.done) break;
  }
  return { before, worn: worn(), life: p.maximumStatA, energy: p.maximumStatB, frames: g.frameNo - start };
};
