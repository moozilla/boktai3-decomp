#include "scene/actor/modifier_list.h"

void ModifierMenu_DecodeItemCursor(struct ModifierCursor *, u32);

void ModifierMenu_InitSavedCursors(struct ModifierMenu *menu)
{
    struct ModifierSelection *pending = &menu->pending;
    ModifierMenu_DecodeItemCursor(&menu->savedChoices[0].cursor, pending->sourceIds[0]);
    ModifierMenu_DecodeItemCursor(&menu->savedChoices[1].cursor, pending->selectedId);
    ModifierMenu_DecodeItemCursor(&menu->savedChoices[2].cursor, pending->secondaryId);
}
