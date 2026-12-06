#include "global.h"

struct Unk08121848 {
    u32 unk0;
};

struct Unk08121848 *SceneColliderEffect_AllocateSlot(void *);

// &p->unk0 == p, but agbcc keeps the null test for the address expression
u32 *SceneColliderEffect_AllocateSprite(void *pool)
{
    struct Unk08121848 *p = SceneColliderEffect_AllocateSlot(pool);
    if (!p)
        return NULL;
    return &p->unk0;
}
