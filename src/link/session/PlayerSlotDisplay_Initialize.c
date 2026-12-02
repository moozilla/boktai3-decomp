#include "global.h"
#include "engine/video/display_animation.h"
#include "link/session/player_slot_display_entry.h"
struct PlayerSlotDisplay {
    u8 task[0x18];
    struct PlayerSlotDisplaySlot slots[4];
    void *sequenceResource;
};
#include "engine/ram.h"
s32 PlayerSlotDisplay_Initialize(struct PlayerSlotDisplay *display)
{
    s32 i;
    for (i = 0; i < 4; i++) {
        if (!AnimData_Load(display->slots[i].resource, 0x409C))
            return -1;
        Sprite_Init(&display->slots[i].sprite.render, display->slots[i].resource, 0);
        display->sequenceResource = ScriptProc_Start(0x922E, 0x1C22);
        Anim_SetSequence(&display->slots[i].sequence, display->sequenceResource, 1, 0, 0);
        Memory_Clear(&display->slots[i].sprite.render.position, 8);
        display->slots[i].active = 0;
        display->slots[i].sprite.render.flags |= 0x11;
        display->slots[i].sprite.render.priority = 1;
    }
    gSpriteSlots = display;
    return 0;
}
