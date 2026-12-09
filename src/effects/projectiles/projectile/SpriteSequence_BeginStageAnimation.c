#include "effects/projectiles/projectile_task.h"
void *ResourceRegistry_GetResource(u16);
void ProjectileTask_SetTrailSpriteResources(void *, u32);
void ProjectileTask_UpdateTrailImpact(void);
extern const u32 gProjectileTrailResources[];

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
    ProjectileTask_SetTrailSpriteResources(group, gProjectileTrailResources[params->element]);
    return 0;
}
