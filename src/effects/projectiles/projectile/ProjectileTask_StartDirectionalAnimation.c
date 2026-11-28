#include "effects/projectiles/projectile_task.h"
void ProjectileTask_StepTimedSequence(void);

s32 ProjectileTask_StartDirectionalAnimation(struct Task4E01Projectile *p)
{
    struct Task4E01Params *params = &p->params;
    u8 facing;
    p->runtime.resource = ScriptProc_Start(0x922e, 0x32d7);
    facing = (((u16)params->direction + 0x70) >> 5) & 7;
    Anim_RestartSequence(&p->runtime.sequence, p->runtime.resource, 7, facing, 0);
    PlayerCue_StepSequenceEnded(&p->sprite, &p->runtime.sequence);
    Projectile_SetUpdateCallback(params, ProjectileTask_StepTimedSequence);
    return 0;
}
