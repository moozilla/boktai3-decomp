#include "effects/projectiles/projectile_task.h"
#include "engine/input.h"
void *ResourceRegistry_GetResource(u16);
void ProjectileTask_ClearTrailSprites(void *);
void ProjectileTask_SpawnTrailSprite(void *, void *);
void Collider_SetAttackProperties(void *, s32, s32, s32, s32, s32);
void ProjectileTask_UpdateTrailSprites(void *, void *);
void ProjectileTask_UpdateTimedSprite(void);

s32 ProjectileTask_UpdateTrailImpact(struct Task4E01Projectile *p)
{
    struct Task4E01Params *params = &p->params;
    void *group;
    group = ResourceRegistry_GetResource(0x4E01);
    if (!group)
        return -1;
    if ((p->frame & 0x1f) == 0x1f) {
        p->runtime.trailFrame++;
        if (p->runtime.trailFrame > 3) {
            p->runtime.trailFrame = 3;
            ProjectileTask_ClearTrailSprites(group);
        }
    }
    {
        struct ContactSwarmSprite *sprite = &p->sprite;
        sprite->flags &= ~1;
        if ((p->frame & 7) == 0) {
            s32 trailFrame = p->runtime.trailFrame;
            sprite->frame = trailFrame + 0x19;
        } else if ((p->frame & 7) == 3) {
            if (p->runtime.trailFrame == 0) {
                sprite->flags |= 1;
            } else {
                s32 trailFrame = p->runtime.trailFrame;
                sprite->frame = trailFrame + 0x18;
            }
        }
    }
    if ((p->frame & 1) && p->runtime.trailFrame <= 2)
        ProjectileTask_SpawnTrailSprite(group, p);
    {
        u32 mask = ~2;
        p->flags = mask & p->flags;
    }
    if (!(gPadState[0].held & B_BUTTON)) {
        struct ContactCollider *collider;
        s32 width = p->runtime.trailFrame * 4 + 8;
        Projectile_SetCollisionSize(params, width, 0x50, width);
        collider = &p->colliders[0];
        collider->bounds = params->bounds;
        {
            s32 direction = params->direction;
            collider->direction = direction;
        }
        p->runtime.turn = ((u16)params->direction + 0x70) >> 5 & 7;
        if (p->runtime.trailFrame > 0)
            params->damage[2] = p->runtime.trailFrame * params->damage[2];
        Collider_SetAttackProperties(collider, params->damage[2], params->damage[3],
                                     params->damage[0], params->damage[1], params->damage[4]);
        params->callback = (void *)ProjectileTask_UpdateTimedSprite;
        p->frame = 0;
        ProjectileTask_ClearTrailSprites(group);
        if ((s16)params->unknown3A == 0)
            Sound_PlaySong(0xCD);
    }
    ProjectileTask_UpdateTrailSprites(group, p);
    return 1;
}
