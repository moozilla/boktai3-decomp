#include "scene/actor/scene_actor_control.h"
void SceneActorControl_NoOp(struct SceneActorControlManager *, struct SceneActorControlSlot *);
void SceneActorControl_TickActive(struct SceneActorControlManager *,
                                  struct SceneActorControlSlot *);
void SceneActorControl_TickDeparture(struct SceneActorControlManager *,
                                     struct SceneActorControlSlot *);
static void (*sSceneActorControlKindHandlers[])(struct SceneActorControlManager *,
                                                struct SceneActorControlSlot *) = {
    SceneActorControl_NoOp,
    SceneActorControl_TickActive,
    SceneActorControl_TickDeparture,
};
void SceneActorControl_ClearUnusedParameters(struct SceneActorControlManager *);
s32 SceneActorControl_Update(struct SceneActorControlManager *manager)
{
    struct SceneActorControlSlot *slots = manager->slots;
    if (manager->used) {
        s32 i;
        for (i = 0; i < 8; i++) {
            if (SceneActorControl_IsUsed(manager, i))
                sSceneActorControlKindHandlers[slots[i].kind](manager, &slots[i]);
        }
        SceneActorControl_ClearUnusedParameters(manager);
    }
    return 0;
}
