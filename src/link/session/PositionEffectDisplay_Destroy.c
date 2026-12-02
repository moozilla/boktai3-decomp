#include "global.h"
#include "link/session/player_slot_display_entry.h"
#include "engine/ram.h"
struct PlayerSlotDisplay {
    u8 task[0x18];
    struct PlayerSlotDisplaySlot slots[4];
    void *sequenceResource;
};
void Sprite_Remove(void *);
s32 PositionEffectDisplay_Destroy(struct PlayerSlotDisplay *display)
{
    s32 i;
    for (i = 0; i < 4; i++) {
        if (display->slots[i].sprite.render.active)
            Sprite_Remove(&display->slots[i].sprite.render);
    }
    gSpriteSlots = 0;
    return 0;
}
