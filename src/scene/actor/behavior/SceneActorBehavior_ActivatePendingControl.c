#include "scene/motion/scene_actor_availability.h"
#include "scene/actor/scene_actor_behavior.h"
#include "scene/actor/scene_actor_control_begin.h"
static inline u8 HasPendingControl(u32 pending)
{
    if (pending)
        return 1;
    return 0;
}
void SceneActorBehavior_ActivatePendingControl(struct RoomActor *actor)
{
    u32 *flags;
    u32 clear;
    void (*control)(struct RoomActor *, s32);
    u32 kind;
    if (SceneActor_ActionsBlocked(actor)) {
        u32 *field = &actor->pendingControlFlags;
        u32 mask = ~SCENE_ACTOR_PENDING_CONTROL;
        *field &= mask;
        return;
    }
    {
        u32 mask = SCENE_ACTOR_PENDING_CONTROL;
        u32 *field;
        u32 pending;
        field = &actor->pendingControlFlags;
        pending = *field & mask;
        flags = field;
        if (!HasPendingControl(pending)) {
            actor->pendingControl = 0;
            actor->pendingControlData = 0;
            return;
        }
    }
    clear = ~SCENE_ACTOR_PENDING_CONTROL;
    *flags &= clear;
    control = (void (*)(struct RoomActor *, s32))actor->pendingControl;
    kind = actor->pendingControlKind;
    SceneActorControl_BeginWithPendingFlags((struct ChaseActor *)actor, (void *)control, kind,
                                            flags);
    if (actor->pendingControlData) {
        Callback_InvokeActor((void *)actor->pendingControlRelease,
                             (void *)actor->pendingControlData);
        actor->pendingControlData = 0;
    }
}
