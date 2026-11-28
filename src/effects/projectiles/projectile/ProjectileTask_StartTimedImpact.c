#include "effects/projectiles/projectile_task.h"
void ProjectileTask_UpdateGrowingImpact(void);

// confidence=low: initializes a small collision, starts its script and first animation frame.
s32 ProjectileTask_StartTimedImpact(struct Task4E01Projectile *p)
{
    struct Task4E01Params *params = &p->params;
    p->runtime.radius = 8;
    Projectile_SetCollisionSize(params, 8, 0x50, 8);
    {
        struct ContactCollider *collider = &p->colliders[0];
        collider->bounds = p->params.bounds;
    }
    p->runtime.resource = ScriptProc_Start(0x922e, 0x32d7);
    Anim_RestartSequence(&p->runtime.sequence, p->runtime.resource, 3, 0, 0);
    PlayerCue_StepSequenceEnded(&p->sprite, &p->runtime.sequence);
    Projectile_SetUpdateCallback(params, ProjectileTask_UpdateGrowingImpact);
    return 0;
}
