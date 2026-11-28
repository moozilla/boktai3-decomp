#include "global.h"
#include "player/player.h"
#include "objects/sun_orb/sun_orb_effect.h"

s32 OrbitEffect_UpdateContraction(struct OrbitEffect *effect, s32 slot)
{
    u32 done;

    if (gPlayers[0]->tetherMode != 0x1A)
        effect->scale -= 0x4000;
    if (effect->scale > 0) {
        done = 0;
    } else {
        effect->scale = 0;
        done = 1;
    }
    return done;
}
