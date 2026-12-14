#include "global.h"
#include "engine/ram.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
s32 Hresvelgr_HasAdjacentOverride(struct HresvelgrTravelActor *);
void Hresvelgr_UpdateRepeatedTravelVolley(struct HresvelgrTravelActor *actor)
{
    struct HresvelgrTravelActor *self = actor;
    struct BossActionState *action = &actor->behavior;
    if (Hresvelgr_EnterVulnerableBehavior(actor)) {
        ActionState_Reset(action);
        gOffsetActorAnimationRepeats = 0;
    }
    switch (action->state) {
        case 0:
            if (!action->frame) {
                Hresvelgr_SetActionAnimation(self, HRESVELGR_MOVE_TARGETED_TRAVEL);
                action->frame++;
            } else if (self->base.actionFinished)
                ActionState_SetState(action, 1);
            break;
        case 1:
            if (!action->frame) {
                if (Hresvelgr_HasAdjacentOverride(self))
                    ActionState_SetState(action, 2);
                else {
                    Hresvelgr_SetActionAnimation(self, HRESVELGR_MOVE_RANDOM_VOLLEY);
                    action->frame++;
                }
            } else if (self->base.actionFinished) {
                if (++gOffsetActorAnimationRepeats > 4)
                    ActionState_SetState(action, 3);
                else
                    ActionState_SetState(action, 0);
            }
            break;
        case 2:
            if (!action->frame) {
                Hresvelgr_SetActionAnimation(self, HRESVELGR_MOVE_NEAREST_POINT_TRAVEL);
                action->frame++;
            } else if (self->base.actionFinished)
                ActionState_SetState(action, 1);
            break;
        case 3:
            actor->behaviorFinished = 1;
            break;
    }
}
