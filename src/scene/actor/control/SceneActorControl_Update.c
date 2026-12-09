#include "scene/actor/scene_actor_control.h"
void SceneActorControl_NoOp(struct SceneActorControlManager *, struct SceneActorControlSlot *);
void SceneActorControl_TickActive(struct SceneActorControlManager *,
                                  struct SceneActorControlSlot *);
void SceneActorControl_TickDeparture(struct SceneActorControlManager *,
                                     struct SceneActorControlSlot *);
static void (*const sSceneActorControlKindHandlers[])(struct SceneActorControlManager *,
                                                      struct SceneActorControlSlot *) = {
    SceneActorControl_NoOp,
    SceneActorControl_TickActive,
    SceneActorControl_TickDeparture,
};
void SceneActorControl_ClearUnusedParameters(struct SceneActorControlManager *);
s32 SceneActorControl_Update(struct SceneActorControlManager *p)
{
    struct SceneActorControlSlot *slots = p->slots;
    if (p->used) {
        s32 i;
        for (i = 0; i < 8; i++) {
            if (SceneActorControl_IsUsed(p, i)) {
                struct SceneActorControlSlot *s = (void *)(i * sizeof(*slots) + (u32)slots);
                sub_08249240(p, s, sSceneActorControlKindHandlers[s->kind]);
            }
        }
        SceneActorControl_ClearUnusedParameters(p);
    }
    return 0;
}
