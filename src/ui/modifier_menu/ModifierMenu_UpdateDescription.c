#include "scene/actor/modifier_list.h"
u32 StateFlags_GetCategoryBit(s32, s32);
void ScrollingDialogue_SetScript(const u8 *);
static const u8 sModifierMenuEmptyDescription[] = {0x20, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0};
void ModifierMenu_UpdateDescription(struct ModifierMenu *menu)
{
    const u8 *text = 0;
    switch (menu->state) {
        case 0: {
            const u8 *source = menu->textSources[0];
            s32 index = menu->mode;
            text = Text_LookupString(Script_ParseStringRef(source) + index);
            break;
        }
        case 1:
            if (menu->mode == 0) {
                if (StateFlags_GetCategoryBit(menu->choice.cursor.category,
                                              menu->choice.cursor.index)) {
                    u32 offset = (menu->choice.cursor.category + 7) * sizeof(*menu->textSources);
                    s32 index;
                    const u8 **source = menu->textSources;
                    source = (const u8 **)((u8 *)source + offset);
                    index = menu->choice.cursor.index;
                    text = Text_LookupString(Script_ParseStringRef(*source) + index);
                } else {
                    text = Text_LookupString(Script_ParseStringRef(menu->textSources[0]) + 6);
                }
            } else if (menu->mode == 1) {
                s32 category = menu->choice.cursor.category;
                s32 item = menu->choice.cursor.index;
                if (StateFlags_GetCategoryBit(4, category * 6 + item)) {
                    s32 column = menu->choice.cursor.category;
                    s32 row = menu->choice.cursor.index;
                    const u8 *source = menu->textSources[11];
                    s32 index = column * 6 + row;
                    text = Text_LookupString(Script_ParseStringRef(source) + index);
                } else {
                    text = Text_LookupString(Script_ParseStringRef(menu->textSources[0]) + 6);
                }
            } else {
                s32 category = menu->choice.cursor.category;
                s32 item = menu->choice.cursor.index;
                if (StateFlags_GetCategoryBit(5, category * 6 + item)) {
                    s32 column = menu->choice.cursor.category;
                    s32 row = menu->choice.cursor.index;
                    const u8 *source = menu->textSources[12];
                    s32 index = column * 6 + row;
                    text = Text_LookupString(Script_ParseStringRef(source) + index);
                } else {
                    text = Text_LookupString(Script_ParseStringRef(menu->textSources[0]) + 6);
                }
            }
            break;
        case 2:
        default:
            break;
    }
    if (text)
        ScrollingDialogue_SetScript(text);
    else
        ScrollingDialogue_SetScript(sModifierMenuEmptyDescription);
}
