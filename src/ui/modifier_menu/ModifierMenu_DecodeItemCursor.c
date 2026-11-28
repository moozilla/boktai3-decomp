#include "scene/actor/modifier_list.h"

s32 Div(s32, s32);
s32 Mod(s32, s32);

void ModifierMenu_DecodeItemCursor(struct ModifierCursor *cursor, u32 item)
{
    cursor->category = Div(item, 6);
    cursor->index = Mod(item, 6);
}
