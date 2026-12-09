#include "effects/projectiles/projectile_task.h"
void *ResourceRegistry_GetResource(u16);
void ProjectileTask_SetTrailSpriteResources(void *, u32);
void ProjectileTask_UpdateTrailImpact(void);
static const u32 sProjectileTrailResources[] = {0x3, 0xF, 0x7, 0x9, 0xB, 0xD, 0x5, 0x3, 0x3};

s32 SpriteSequence_BeginStageAnimation(struct Task4E01Projectile *p)
{
    struct Task4E01Params *params = &p->params;
    void *group = ResourceRegistry_GetResource(0x4E01);
    struct ContactSwarmSprite *sprite;
    if (!group)
        return -1;
    p->runtime.trailFrame = 1;
    sprite = &p->sprite;
    sprite->frame = 0x1A;
    Projectile_SetUpdateCallback(params, ProjectileTask_UpdateTrailImpact);
    ProjectileTask_SetTrailSpriteResources(group, sProjectileTrailResources[params->element]);
    return 0;
}
