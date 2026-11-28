#include "effects/projectiles/projectile_task.h"
void ProjectileTask_UpdateExpandingImpact(void);

// confidence=low: selects the initial impact sequence according to projectile flags.
s32 ProjectileTask_StartImpactAnimation(struct Task4E01Projectile *p)
{
    struct Task4E01Params *params = &p->params;
    void *resource = ScriptProc_Start(0x922e, 0x32d7);
    p->runtime.resource = resource;
    if (params->flags & 0x10) {
        Anim_RestartSequence(&p->runtime.sequence, resource, 0, 0, 0);
    } else {
        params->count = 3;
        Anim_RestartSequence(&p->runtime.sequence, resource, 5, 0, 0);
    }
    PlayerCue_StepSequenceEnded(&p->sprite, &p->runtime.sequence);
    p->runtime.radius = 8;
    Projectile_SetUpdateCallback(params, ProjectileTask_UpdateExpandingImpact);
    return 0;
}
