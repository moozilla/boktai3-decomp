#include "scene/actor/modifier_list.h"
#include "engine/input.h"
extern u8 gModifierMenuCategoryCounts[];
void TextWindow_StopPlayback(s32);
void Sound_PlaySong(u32);
void ModifierMenu_HandleChangedInput(struct ModifierMenu *menu)
{
    if (menu->stateFrame > 39 && (gPadState[0].pressed & (A_BUTTON | B_BUTTON))) {
        TextWindow_StopPlayback(menu->windowIds[MODIFIER_WINDOW_DETAIL]);
        menu->state = 0;
        menu->stateFrame = 0;
        if (menu->choice.cursor.category >= gModifierMenuCategoryCounts[menu->mode])
            menu->choice.cursor.category = 0;
        menu->dirtyFlags = -1;
        Sound_PlaySong(0xdd);
    }
}
