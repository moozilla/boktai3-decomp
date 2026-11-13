#include "octopus.h"

void SceneMessages_UnregisterReceiver(void *);

void Shadow_Destroy(void *);

void TerrainOverlay_QueueRemoveActor(void *);

void SceneBody_Unregister(void *);

void SceneActorRegistry_UnlinkActor(void *);

static inline u8 tst(u16 *a, u32 m)
{
    if (*a & m)
        return 1;
    return 0;
}

u32 Octopus_Destroy(struct Octopus *actor)
{
    u8 *p = actor->drawable;
    u8 *q;
    u32 m;
    u32 v;
    if (actor->drawableKind == 0)
        Sprite_Remove(p);
    else
        Anim_Remove(&((struct SceneActorAnimationTileDrawable *)p)->tile);
    Heap_Free(p);
    m = 0x100;
    if (tst(&actor->flags2C0, m))
        SceneMessages_UnregisterReceiver(&actor->receiver);
    {
        u8 *r = actor->shadow;
        if (*r == 1)
            Shadow_Destroy(r);
    }
    m = 0x2000000;
    v = ((struct SceneActorRegistryResetView *)actor)->flags2D0 & m;
    q = (void *)&actor->body;
    if (v == 0)
        TerrainOverlay_QueueRemoveActor(q);

    SceneBody_Unregister(q);
    Collider_Remove(&actor->colliderA);
    SceneActorRegistry_UnlinkActor(actor);
    return 0;
}
