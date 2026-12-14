#include "scene/collision/contact_actor.h"
#include "player/player.h"
void ContactActor_InitializeSlot(struct ContactActorPool *, struct ContactActor *, s32);
void Palette_InterpolateBanks(void *, void *, void *, s32, s32);
s32 ContactActorPool_Initialize(struct ContactActorPool *pool, u32 mode, u32 resourceId,
                                u32 healthId)
{
    void *from;
    void *to;
    struct ContactActor *slot;
    s32 i;

    pool->resourceColliderId = resourceId;
    pool->healthColliderId = healthId;
    pool->hideRequested = 0;
    pool->state = 0;
    pool->mode = mode;
    pool->sequenceResource = ScriptProc_Start(0x922E, 0x5BB7);
    from = gPaletteBankData + 0x5A60;
    to = gPaletteBankData + 0x5AA0;
    Palette_InterpolateBanks(pool->tileData, from, to, 64, 6);
    slot = pool->slots;
    for (i = 0; i < 16; i++, slot++)
        ContactActor_InitializeSlot(pool, slot, i);
    for (i = 0; i < pool->mode; i++) {
        struct Player *player = gPlayers[i];
        pool->targets[i] = &player->body.position;
    }
    return 0;
}
