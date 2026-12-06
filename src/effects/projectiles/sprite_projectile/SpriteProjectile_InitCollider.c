#include "effects/projectiles/sprite_projectile.h"
#include "scene/collision/packed_contact_halfwords.h"
#include "scene/collision/packed_contact_vector.h"
// initializes the projectile attack collider (16x32x16) with attack properties and SpriteProjectile_OnContact callback; called by SpriteProjectile_Creat
void Collider_Init(void *, u32, u32, u32, u32, struct PackedContactVector *,
                   struct PackedContactVector *);
void Collider_SetAttackProperties(void *, u32, u32, u32, u32, u32);
void Collider_SetCallback(void *, void *, void *);
void Collider_SetPosition(void *, void *, u32);
void SpriteProjectile_OnContact(void);

void SpriteProjectile_InitCollider(struct Projectile *projectile, u32 power, u32 knockbackPower,
                  u32 attributes, u32 invincibilityFrames)
{
    struct PackedContactVector size, offset;
    size.x = 0x10;
    size.y = 0x20;
    size.z = 0x10;
    offset.x = 0;
    offset.y = 0;
    offset.z = 0;
    Collider_Init(projectile->collider, 0, 0x2001, 0, 0x10, &size, &offset);
    Collider_SetAttackProperties(projectile->collider, power, knockbackPower, 0, attributes, invincibilityFrames);
    Collider_SetCallback(projectile->collider, SpriteProjectile_OnContact, projectile);
    Collider_SetPosition(projectile->collider, &projectile->sprite.position, 0);
}
