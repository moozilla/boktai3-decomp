#include "engine/engine_pause.h"
#include "scene/motion/route_sprite_actor.h"
#include "engine/ram.h"
extern u32 gPlayerSlotStatus[4];
static inline u8 Occupied(u32 *mask, s32 index)
{
    if (*mask & (1 << index))
        return TRUE;
    return FALSE;
}
static inline u32 Locked(void)
{
    u32 mask = 4;
    return gPlayerSlotStatus[0] & mask;
}
s32 RouteSpritePool_Tick(struct RouteSpritePool *pool)
{
    struct RouteSpriteActor *start = pool->slots;
    if (pool->occupiedMask && !Engine_PauseBits(0x400) && !Locked()) {
        s32 i;
        for (i = 0; i < 4; i++) {
            if (Occupied(&pool->occupiedMask, i))
                gRouteSpriteStateHandlers[start[i].state](pool, &start[i]);
        }
    }
    return 0;
}
