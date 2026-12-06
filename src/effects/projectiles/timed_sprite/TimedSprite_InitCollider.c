#include "effects/projectiles/timed_sprite.h"
#include "scene/collision/packed_contact_halfwords.h"
#include "scene/collision/packed_contact_vector.h"
void Collider_Init(void *, u32, u32, u32, u32, struct PackedContactVector *,
                   struct PackedContactVector *);
void Collider_SetAttackProperties(void *, u32, u32, u32, u32, u32);
void Collider_SetCallback(void *, void *, void *);
void Collider_SetPosition(void *, void *, u32);
void TimedSprite_OnContact(void);

void TimedSprite_InitCollider(struct TimedSprite *sprite, u32 damage, u32 knockback, u32 element,
                              u32 extra)
{
    struct PackedContactVector size, offset;
    size.x = 0x20;
    size.y = 0x40;
    size.z = 0x20;
    offset.x = 0;
    offset.y = 0;
    offset.z = 0;
    Collider_Init(&sprite->collider, 0, 0x2001, 0, 0x10, &size, &offset);
    Collider_SetAttackProperties(&sprite->collider, damage, knockback, 0, element, extra);
    Collider_SetCallback(&sprite->collider, TimedSprite_OnContact, sprite);
    Collider_SetPosition(&sprite->collider, &sprite->sprite.position, 0);
}
