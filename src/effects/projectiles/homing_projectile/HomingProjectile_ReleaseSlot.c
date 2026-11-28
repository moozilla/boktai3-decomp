#include "effects/projectiles/homing_projectile.h"

void Sprite_Remove(void *);

void HomingProjectile_ReleaseSlot(struct HomingManager *manager, struct HomingSlot *p, u32 index)
{
    struct HomingCollider *collider;
    manager->count--;
    collider = &p->primaryCollider;
    collider->flags |= 4;
    p->sprite.flags |= 1;
    Sprite_Remove(&p->sprite);
    manager->activeMask &= ~(1 << index);
}
