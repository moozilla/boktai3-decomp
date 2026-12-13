#include "scene/motion/scene_actor_availability.h"
#include "scene/actor/scene_actor_behavior.h"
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
    const void *control;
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
    control = actor->pendingControl;
    kind = actor->pendingControlKind;
    actor->controlEntered = 1;
    actor->stepDone = 0;
    actor->controlKind = kind;
    actor->target = control;
    actor->controlFrame = 0;
    *flags &= clear;
    {
        unsigned long long offset = 0x82;
        offset *= 2;
        *(const void **)((u32)actor + offset) = NULL;
    }
    if (actor->pendingControlData) {
        Callback_InvokeActor((void *)actor->pendingControlRelease,
                             (void *)actor->pendingControlData);
        actor->pendingControlData = 0;
    }
}
