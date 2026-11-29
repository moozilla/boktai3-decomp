#include "engine/ram.h"
#include "scene/actor/modifier_list.h"

void ModifierMenu_DrawSelectedLabels(struct ModifierMenu *);
void ModifierMenu_DrawAvailableLabels(struct ModifierMenu *);

void ModifierMenu_RefreshTextLabels(struct ModifierMenu *menu)
{
    if (menu->mainWindow >= 0) {
        TextWindow_SetScript(menu->mainWindow, menu->textSources[0]);
        TextWindow_SetString(menu->mainWindow, 0, &gGameState->playerName[16]);
        TextWindow_Refresh(menu->mainWindow, 3);
        TextWindow_StartPlayback(menu->mainWindow);
    }
    switch (menu->state) {
        case 0:
            ModifierMenu_DrawSelectedLabels(menu);
            break;
        case 1:
            ModifierMenu_DrawAvailableLabels(menu);
            break;
        case 2:
            ModifierMenu_DrawSelectedLabels(menu);
            break;
    }
}
