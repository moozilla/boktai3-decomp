#include "effects/projectiles/timed_sprite.h"

struct TimedSprite *DirectionalProjectile_AllocateSlot(struct TimedSpritePool *);

struct DisplaySequenceSprite *DirectionalProjectile_AllocateSprite(struct TimedSpritePool *pool)
{
    struct TimedSprite *sprite = DirectionalProjectile_AllocateSlot(pool);
    if (!sprite)
        return NULL;
    return &sprite->sprite;
}
