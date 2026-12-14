#include "bosses/sabata/sabata.h"
#include "engine/engine.h"
#include "player/player.h"

s32 Sabata_GetAttackActivity(struct Sabata *volume)
{
    s32 result;
    u32 mask;
    if (volume->lastDamage > 0) {
    active:
        return 1;
    }
    mask = 1;
    if (mask & volume->base.actionFlags) {
        if (volume->sunDamageCooldown == 0)
            goto active;
        result = 2;
    } else {
        result = 0;
    }
    return result;
}
