#include "effects/projectiles/projectile_pool.h"

void ProjectileConfig_SetMovement(struct ProjectileConfig *, u32, u32, u32, u32);
void ProjectileConfig_SetCollision(struct ProjectileConfig *, u32, u32, u32, u32, u32);
void ProjectileConfig_SetCollisionExtents(struct ProjectileConfig *, u16, u16, u16);
void ProjectileConfig_SetCollisionOffset(struct ProjectileConfig *, u16, u16, u16);
void ProjectileConfig_SetAppearance(struct ProjectileConfig *, u32, u32, u32);
void ProjectileConfig_SetAnimation(struct ProjectileConfig *, u32, u32, u32);
void ProjectileConfig_SetUpdateCallback(struct ProjectileConfig *, ProjectileSlotUpdate);
void ProjectileConfig_SetVerticalMotion(struct ProjectileConfig *, u32, u32);
s32 TimedSpriteEffect_UpdateDefault(struct ProjectileSlot *, s32);

void ProjectileConfig_Init(struct ProjectileConfig *config)
{
    Memory_Clear(config, sizeof(*config));
    ProjectileConfig_SetMovement(config, 0, 0x3c, 0, 0);
    ProjectileConfig_SetCollision(config, 0, 0, 0xa, 0x14, 0x14);
    ProjectileConfig_SetCollisionExtents(config, 8, 0x20, 8);
    ProjectileConfig_SetCollisionOffset(config, 0, 0, 0);
    ProjectileConfig_SetAppearance(config, 0x848F, 0, -1);
    ProjectileConfig_SetAnimation(config, 0, 0, 0);
    ProjectileConfig_SetUpdateCallback(config, TimedSpriteEffect_UpdateDefault);
    ProjectileConfig_SetVerticalMotion(config, 0, 0);
    config->spriteFlag = 0;
    config->persist = 0;
}
