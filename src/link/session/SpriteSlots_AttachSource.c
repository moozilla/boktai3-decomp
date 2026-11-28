#include "global.h"
#include "link/session/player_slot_display_entry.h"
#include "engine/ram.h"
struct PlayerSlotDisplay {
    u8 task[0x18];
    struct PlayerSlotDisplaySlot slots[4];
    void *sequenceResource;
};
struct PlayerSlotDisplay *PositionEffectDisplay_Create(void);
s32 SpriteSlots_AttachSource(const struct ContactPosition *source)
{
    struct PlayerSlotDisplay *initial = (void *)gSpriteSlots;
    struct PlayerSlotDisplay *display;
    s32 i;
    if (!initial) {
        display = PositionEffectDisplay_Create();
        if (!display)
            return -1;
    } else {
        display = initial;
    }
    for (i = 0; i < 4; i++) {
        if (!display->slots[i].active) {
            display->slots[i].source = source;
            display->slots[i].sprite.flags &= ~1;
            display->slots[i].active = 1;
            return i;
        }
    }
    return -1;
}
