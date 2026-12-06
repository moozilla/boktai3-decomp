#include "global.h"
#include "link/panel/link_panel.h"
// Clears the three link panel text windows; counterpart of SlotMenu_CreateTextWindows
void TextWindow_Clear(u32);

void SlotMenu_ClearTextWindows(struct LinkPanel *panel)
{
    TextWindow_Clear(panel->mainWindow);
    TextWindow_Clear(panel->firstWindow);
    TextWindow_Clear(panel->secondWindow);
}
