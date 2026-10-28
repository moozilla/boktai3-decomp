#include "hit_switch.h"
extern u8 *gPlayers;
void HitSwitch_UpdateCompletedBobbing(struct HitSwitchEntry *entry)
{
    if (*(u16 *)(gPlayers + 0x28A) == entry->cellIndex) {
        if (entry->sprite.position.y == entry->world.y)
            Sound_PlaySong(691);
        if (entry->sprite.position.y > entry->world.y - 16)
            entry->sprite.position.y -= 2;
    } else if (entry->sprite.position.y < entry->world.y)
        entry->sprite.position.y += 2;
}
