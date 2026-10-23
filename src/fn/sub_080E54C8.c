#include "global.h"
#include "scene_actor_control_phase.h"
/* Dog_UpdateActionPhase: queues control 2 once, runs the callback while the action timer has expired, else switches phase */
u8 SceneActorReaction_BeginContactResponse(struct SceneActorRegistryResetView *);
static inline void SelectControl(struct SceneActorRegistryResetView *p, void *control, u32 kind)
{
    p->field2B2 = 1;
    p->field2B0 = 0;
    p->field2B5 = kind;
    p->target = control;
    p->field2C8 = 0;
    {
        u32 *flags = &p->flags114;
        s32 mask = -2;
        *flags &= mask;
    }
    p->word104 = 0;
}
u8 Dog_IsActionTimerExpired(struct SceneActorRegistryResetView *);
void Dog_UpdateActionPhase(struct SceneActorRegistryResetView *p)
{
    if (SceneActorControl_TakeFlag(&p->field2B1)) {
        void *control = p->entryTarget224;
        u32 kind = 2;
        SelectControl(p, control, kind);
    }
    if (Dog_IsActionTimerExpired(p)) {
        if ((u8)Callback_InvokeActor(p, p->update270))
            return;
        if (SceneActorReaction_BeginContactResponse(p))
            return;
    }
    if (p->field2B0) {
        u32 phase = 0x11;
        p->state2A8 = 0;
        p->phase2A9 = 0;
        p->behavior2AA = phase;
        p->counter2AC = 0;
        p->field2B1 = 1;
    } else
        ++p->counter2AC;
}
