#include "effects/projectiles/projectile_pool.h"

void TimedSpriteEffect_OnColliderContact(struct ContactCollider *collider,
                                         struct ContactCollider *other, struct ProjectileSlot *slot)
{
    slot->timer = slot->params.duration;
}
