#include "effects/projectiles/projectile_pool.h"
void ProjectileConfig_Init(void *);
void Sprite_InitUnlinked(void *, void *, u32);
void Collider_SetCallback(void *, void *, void *);
void Collider_SetAttackProperties(void *, s32, s32, u32, u32, s32);
void TimedSpriteEffect_OnColliderContact(void);
void TimedSpriteEffect_InitSlot(struct TimedProjectilePool *pool, struct ProjectileSlot *slot,
                                s32 index)
{
    struct ProjectileConfig *config = &slot->params;
    ProjectileConfig_Init(config);
    slot->timer = 0;
    ZeroFill8(&slot->velocity);
    AnimData_Load(slot->graphics, config->graphicsId);
    Sprite_InitUnlinked(&slot->sprite, slot->graphics, 1);
    Collider_Init(&slot->collider, 0, 0x2001, 0, 16, &config->bounds, &config->offset);
    Collider_SetCallback(&slot->collider, TimedSpriteEffect_OnColliderContact, slot);
    Collider_SetAttackProperties(&slot->collider, config->power, config->knockback,
                                 config->rewardFlags, config->attackFlags, config->immunity);
}
