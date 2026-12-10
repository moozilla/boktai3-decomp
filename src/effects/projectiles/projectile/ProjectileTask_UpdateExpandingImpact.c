#include "effects/projectiles/projectile_task.h"
#include "engine/word_flags.h"

u32 sub_08249498(u32, u32);
void ProjectileTask_BeginImpactAnimation(void *);
void ProjectileTask_SpawnImpactChildren(void *);

s32 ProjectileTask_UpdateExpandingImpact(struct Task4E01Projectile *p)
{
    struct Task4E01Params *params = &p->params;
    struct DisplaySequenceState *state;
    u8 ended;
    u32 tick;
    struct ContactSwarmSprite *sprite;
    if (--params->speed <= 3)
        params->speed = 4;
    else
        WordFlags_Set(1, &p->flags);
    if (!(params->flags & 0x10) || (p->frame & 3) == ((params->flags & 0xF00) >> 8))
        WordFlags_Set(2, &p->flags);
    sprite = &p->sprite;
    ended = PlayerCue_StepSequenceEnded(sprite, &p->runtime.sequence);
    if (ended == 1 && !(params->flags & 0x10) && !p->runtime.restarted) {
        p->runtime.animation = 4;
        state = &p->runtime.sequence;
        Anim_RestartSequence(state, p->runtime.resource, 4, 0, 0);
        PlayerCue_StepSequenceEndedWithFirstFlipMask(&p->sprite, state, ended);
        p->runtime.restarted++;
    }
    tick = p->frame;
    if (sub_08249498(tick, 15) == 14 && tick <= 44) {
        s32 radius = p->runtime.radius += 16;
        Projectile_SetCollisionSize(params, radius, 80, radius);
        {
            struct ContactCollider *collider = &p->colliders[0];
            collider->bounds = params->bounds;
        }
    }
    if (p->frame >= params->lifetime) {
        if (params->flags & 0x10) {
            ProjectileTask_BeginImpactAnimation(p);
        } else {
            params->flags |= 0x40;
            Projectile_SetUpdateCallback(params, ProjectileTask_SpawnImpactChildren);
        }
    }
    return 0;
}
