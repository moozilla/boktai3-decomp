#include "scene/actor/modifier_list.h"

void ModifierMenu_DrawOverview(struct ModifierMenu *);
void ModifierMenu_DrawPendingChoice(struct ModifierMenu *);

void ModifierMenu_DrawStateContents(struct ModifierMenu *menu)
{
    switch (menu->state) {
        case 0:
        case 2:
            ModifierMenu_DrawOverview(menu);
            break;
        case 1:
            ModifierMenu_DrawPendingChoice(menu);
            break;
    }
}
