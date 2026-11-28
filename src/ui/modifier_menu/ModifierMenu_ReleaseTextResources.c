#include "scene/actor/modifier_list.h"

void ScrollingDialogue_HideImmediately(void);
void ModifierMenu_DestroyTextWindows(struct ModifierMenu *);

void ModifierMenu_ReleaseTextResources(struct ModifierMenu *menu)
{
    if (!menu->textReleased) {
        ScrollingDialogue_HideImmediately();
        ModifierMenu_DestroyTextWindows(menu);
        menu->textReleased = 1;
    }
}
