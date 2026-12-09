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
void RouteSpriteActor_TickHopToRandomPoint(struct RouteSpritePool *, struct RouteSpriteActor *);
void RouteSpriteActor_TickWandering(struct RouteSpritePool *, struct RouteSpriteActor *);
void RouteSpriteActor_TickPausing(struct RouteSpritePool *, struct RouteSpriteActor *);
void RouteSpriteActor_TickEmitting(struct RouteSpritePool *, struct RouteSpriteActor *);
void RouteSpriteActor_FinishAnimation(struct RouteSpritePool *, struct RouteSpriteActor *);
static RouteSpriteStateCallback sRouteSpriteStateHandlers[] = {
    RouteSpriteActor_TickInactive,  RouteSpriteActor_TickHopToRandomPoint,
    RouteSpriteActor_TickWandering, RouteSpriteActor_TickPausing,
    RouteSpriteActor_TickEmitting,  RouteSpriteActor_FinishAnimation};

s32 RouteSpritePool_Tick(struct RouteSpritePool *pool)
{
    struct RouteSpriteActor *start = pool->slots;
    if (pool->occupiedMask && !Engine_PauseBits(0x400) && !Locked()) {
        s32 i;
        for (i = 0; i < 4; i++) {
            if (Occupied(&pool->occupiedMask, i))
                sRouteSpriteStateHandlers[start[i].state](pool, &start[i]);
        }
    }
    return 0;
}
