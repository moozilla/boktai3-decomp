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
    void *obj, *effect;
    ProjectileConfig_Init(config);
    slot->timer = 0;
    ZeroFill8(&slot->velocity);
    obj = slot->graphics;
    AnimData_Load(obj, config->graphicsId);
    Sprite_InitUnlinked(&slot->sprite, obj, 1);
    effect = &slot->collider;
    Collider_Init(effect, 0, 0x2001, 0, 16, &config->bounds, &config->offset);
    Collider_SetCallback(effect, TimedSpriteEffect_OnColliderContact, slot);
    Collider_SetAttackProperties(effect, config->power, config->knockback, config->rewardFlags,
                                 config->attackFlags, config->immunity);
}
