#include "bosses/vanargand/vanargand_head_cooldown.h"
#include "system/game_state/game_state.h"

void Sound_PlaySong(u32);
s32 VanargandHead_OnTargetContact(struct ContactCollider *target, s32 event, s32 amount)
{
    struct DepartureActor *actor = target->owner;
    s32 level;
    if (event == 0) {
        actor->slowdownTimer = 15;
        if (amount > 0) {
            level = gGameState->sunLevel + 1;
            if (level <= 2) {
                actor->pendingDamage = actor->healthTenth;
            } else if (level <= 5) {
                actor->pendingDamage = VanargandHead_AddFraction(actor->healthTenth, 2);
            } else {
                actor->pendingDamage = VanargandHead_AddFraction(actor->healthTenth, 1);
            }
        }
        if (amount > 0)
            Sound_PlaySong(0x5c9);
    } else if (event != 1)
        return 0;
    return 1;
}
