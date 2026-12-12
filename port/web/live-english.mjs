// The port executes the unmodified game C. A cartridge built with
// tools/trans has two replacement functions. Mirror their two position
// changes at the same UI events and keep the Japanese data path intact.
export function englishMenu(g) {
  function after(name, apply) {
    let panel;
    g.on(name, ([menu, visible]) => { panel = { menu, visible }; });
    g.on(name, () => {
      if (!panel) return;
      const { menu, visible } = panel;
      panel = null;
      apply(g.at(menu, 'struct SceneHudState'), visible);
    }, { exit: true });
  }
  after('SelectionPanel_UpdateCursor', (menu, visible) => {
    if (visible && menu.settingsRow === 0) menu.settingsArrows[0].position.x = 104;
  });
  after('Hud_SetConfigFirstValueBounds', menu => {
    g.fn.TextWindow_SetBounds(menu.settingsWindows[0][1], 14, 3, 15, 2);
  });
}
