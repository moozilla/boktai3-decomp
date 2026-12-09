#include "global.h"
#include "bosses/vanargand/sprite_trail.h"

void SpriteTrail_UpdateLaunch(void *, struct SpriteTrail *);
void SpriteTrail_BeginImpact(void *, struct SpriteTrail *);
void SpriteGroup_UpdateExpiringSlot(struct SpriteTrailPool *, struct SpriteTrail *, s32);
static void *sVanargandTrailStateHandlers[] = {
    SpriteTrail_UpdateLaunch,
    SpriteTrail_BeginImpact,
    SpriteGroup_UpdateExpiringSlot,
};
void sub_08249244(struct SpriteTrailPool *, struct SpriteTrail *, s32, void *);

u32 SpriteGroup_UpdateSlots(struct SpriteTrailPool *pool)
{
    struct SpriteTrail *trail = pool->entries;
    s32 i;
    for (i = 0; i < 4; i++, trail++) {
        if (pool->activeMask & (1 << i))
            sub_08249244(pool, trail, i, sVanargandTrailStateHandlers[trail->state]);
    }
    return 0;
}
