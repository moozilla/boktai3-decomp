#include "scene/motion/scene_actor_availability.h"
#include "scene/actor/scene_actor_behavior.h"
#include "scene/actor/scene_actor_control_begin.h"

static inline u8 Test(u32 value, u32 mask)
{
    if (value & mask)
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
        u32 mask = ~1;
        *field &= mask;
        return;
    }
    {
        u32 mask = 1;
        u32 *field;
        u32 value;
        field = &actor->pendingControlFlags;
        value = *field & mask;
        flags = field;
        if (!Test(value, value)) {
            actor->pendingControl = 0;
            actor->pendingControlData = 0;
            return;
        }
    }
    clear = ~1;
    *flags &= clear;
    control = (void (*)(struct RoomActor *, s32))actor->pendingControl;
    kind = actor->pendingControlKind;
    SceneActorControl_Install(actor, control, kind);
    SceneActorControl_ClearPending(actor, flags);
    if (actor->pendingControlData) {
        Callback_InvokeActor((void *)actor->pendingControlRelease,
                             (void *)actor->pendingControlData);
        actor->pendingControlData = 0;
    }
}
