#include "bosses/sabata/sabata.h"
#include "engine/engine.h"
#include "player/player.h"

s32 Sabata_GetHurtKind(struct Sabata *sabata)
{
    s32 result;
    u32 mask;
    if (sabata->lastDamage > 0) {
    active:
        return 1;
    }
    mask = 1;
    if (mask & sabata->base.actionFlags) {
        if (sabata->sunDamageCooldown == 0)
            goto active;
        result = 2;
    } else {
        result = 0;
    }
    return result;
}
