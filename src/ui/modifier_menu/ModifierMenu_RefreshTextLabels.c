#include "engine/ram.h"
#include "scene/actor/modifier_list.h"

void ModifierMenu_DrawSelectedLabels(struct ModifierMenu *);
void ModifierMenu_DrawAvailableLabels(struct ModifierMenu *);

void ModifierMenu_RefreshTextLabels(struct ModifierMenu *menu)
{
    if (menu->windowIds[MODIFIER_WINDOW_MAIN] >= 0) {
        TextWindow_SetScript(menu->windowIds[MODIFIER_WINDOW_MAIN], menu->textSources[0]);
        TextWindow_SetString(menu->windowIds[MODIFIER_WINDOW_MAIN], 0, &gGameState->playerName[16]);
        TextWindow_Refresh(menu->windowIds[MODIFIER_WINDOW_MAIN], 3);
        TextWindow_StartPlayback(menu->windowIds[MODIFIER_WINDOW_MAIN]);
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
