#include "objects/warp_circle/warp_circle.h"
#include "scene/actor/scene_event_dispatch.h"

void WarpCircle_RaiseLift(struct WarpCircle *);
void WarpCircle_LowerLift(struct WarpCircle *);

void WarpCircle_ConsumeTriggers(struct WarpCircle *actor)
{
    struct SceneEventReceiver *receiver = &actor->trigger;
    s32 i;

    i = 0;
    if (i < receiver->count[gSceneEventDispatchState->phase])
        do {
            struct SceneEventDispatchState *controller = gSceneEventDispatchState;
            struct SceneEventCommand *message = receiver->pending[controller->phase][i];

            SceneMessages_SetPendingTrigger(receiver, message);
            switch (message->kind) {
                case 5:
                    WarpCircle_SetUpdate(actor, WarpCircle_RaiseLift);
                    break;
                case 6:
                    WarpCircle_SetUpdate(actor, WarpCircle_LowerLift);
                    break;
            }
            i++;
        } while (i < receiver->count[gSceneEventDispatchState->phase]);
}
