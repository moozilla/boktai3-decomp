#include "global.h"
#include "scene/actor/scene_event_state.h"
#include "scene/actor/scene_event_dispatch.h"
#include "scene/collision/contact_position.h"
#include "scene/motion/scene_facing.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"

/* A scene event command with its s16 arguments (SceneEventCommand::value onwards). */
struct HresvelgrCommand {
    u16 id;
    u8 receiverKind, trigger;
    u16 unknown4;
    u8 kind, argumentCount;
    s16 args[3];
};
void Trigger_ConsumePending(void *, s32);
void Hresvelgr_MoveHoldStill(void *);
void Hresvelgr_BeginRestAnimation(void *);
void Hresvelgr_UpdateRandomAnimation(void *);
void Hresvelgr_UpdateRisingProjectile(void *);
void SceneActors_ConfigureEffect(void *, s32, s32, s32);
void Hresvelgr_SetAnimation(void *, void *, void *, u32, u32, u32);

/* The scene commands sent to Hresvelgr (base.messages): 0, 1, 19 and 26 start a scripted step
 * (mode 2) with its move; 9 plays an attached effect; 5 turns him to one of eight directions;
 * 2 places him. */
void Hresvelgr_DispatchSceneMessages(struct HresvelgrTravelActor *p)
{
    struct HresvelgrTravelActor *actor = p;
    struct SceneEventReceiver *trigger = &p->base.messages.queue;
    s32 i = 0;
    if (i < trigger->count[gSceneEventDispatchState->phase]) {
        do {
            const struct SceneEventDispatchState *dispatch = gSceneEventDispatchState;
            struct HresvelgrCommand *message = (void *)trigger->pending[dispatch->phase][i];
            SceneMessages_SetPendingTrigger(trigger, (struct SceneEventCommand *)message);
            switch (message->kind) {
                case 0:
                    Hresvelgr_StartAction(p, 2, 0, 0);
                    Hresvelgr_StartReaction(p, Hresvelgr_MoveHoldStill, HRESVELGR_MOVE_HOLD_STILL);
                    break;

                case 1:
                    Hresvelgr_StartAction(p, 2, 0, 1);
                    Hresvelgr_StartReaction(p, Hresvelgr_BeginRestAnimation, HRESVELGR_MOVE_REST);
                    break;

                case 19:
                    Hresvelgr_StartAction(p, 2, 0, 2);
                    Hresvelgr_StartReaction(p, Hresvelgr_UpdateRandomAnimation,
                                            HRESVELGR_MOVE_RANDOM_ANIMATION);

                    break;

                case 26:
                    actor->side = 1;
                    Hresvelgr_StartAction(p, 2, 0, 3);
                    Hresvelgr_StartReaction(p, Hresvelgr_UpdateRisingProjectile,
                                            HRESVELGR_MOVE_RISING_PROJECTILE);
                    break;

                case 9:
                    SceneActors_ConfigureEffect(p, message->args[0], 180, 180);
                    Trigger_ConsumePending(&p->base.messages, 1);
                    break;

                case 5:
                    p->base.body.direction = (*message->args + 5) << 5;
                    p->base.animationFacing4 = SceneFacing_FourWay(p->base.body.direction);
                    p->base.animationFacing8 = SceneFacing_EightWay(p->base.body.direction);
                    actor->side = p->base.animationFacing4 >> 1;
                    Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData,
                                           actor->animation.sequenceId, actor->animation.mode,
                                           actor->animation.playbackFlags);
                    Trigger_ConsumePending(&p->base.messages, 1);
                    break;

                case 2:
                    p->base.body.position.x = message->args[0];
                    p->base.body.position.y = message->args[1];
                    p->base.body.position.z = message->args[2];
                    actor->animation.position.x = p->base.body.position.x;
                    actor->animation.position.y = p->base.body.position.y;
                    actor->animation.position.z = p->base.body.position.z;
                    Trigger_ConsumePending(&p->base.messages, 1);
                    break;
            }
            i++;
        } while (i < trigger->count[gSceneEventDispatchState->phase]);
    }
}
