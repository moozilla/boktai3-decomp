#include "global.h"
#include "monsters/statue.h"
// Fires Statue_SpawnProjectile on the scripted interval list or every attackInterval ticks

void Statue_SpawnProjectile(struct Statue *);
s32 Mod(s32, s32);

// confidence=low: fires a projectile either on the pattern's next interval (then advances and
// wraps the pattern) or every period frames.
s32 Statue_UpdateAttack(struct Statue *statue)
{
    if (statue->scriptValues) {
        if (statue->timer > statue->intervals[statue->intervalIndex]) {
            Statue_SpawnProjectile(statue);
            statue->timer = 0;
            statue->intervalIndex++;
            if (statue->intervalIndex > statue->intervalCount - 1)
                statue->intervalIndex = 0;
        }
    } else if (Mod(statue->timer, statue->attackInterval) == 0)
        Statue_SpawnProjectile(statue);
    return 0;
}
