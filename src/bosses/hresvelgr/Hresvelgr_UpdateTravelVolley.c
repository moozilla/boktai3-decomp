#include "global.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
s32 Hresvelgr_HasAdjacentOverride(struct HresvelgrTravelActor *);
void Hresvelgr_UpdateTravelVolley(struct HresvelgrTravelActor *actor)
{
    struct HresvelgrTravelActor *self = actor;
    struct BossActionState *action = &actor->behavior;
    if (Hresvelgr_EnterVulnerableBehavior(actor))
        ActionState_Reset(action);
    switch (action->state) {
        case 0:
            if (!action->frame) {
                Hresvelgr_SetActionAnimation(self, HRESVELGR_MOVE_TARGETED_TRAVEL);
                action->frame++;
            } else if (self->base.actionFinished) {
                if (Hresvelgr_HasAdjacentOverride(self))
                    ActionState_SetState(action, 1);
                else
                    ActionState_SetState(action, 2);
            }
            break;
        case 1:
            if (!action->frame) {
                Hresvelgr_SetActionAnimation(self, HRESVELGR_MOVE_NEAREST_POINT_TRAVEL);
                action->frame++;
            } else if (self->base.actionFinished)
                ActionState_SetState(action, 2);
            break;
        case 2:
            if (!action->frame) {
                Hresvelgr_SetActionAnimation(self, HRESVELGR_MOVE_RANDOM_VOLLEY);
                action->frame++;
            } else if (self->base.actionFinished)
                ActionState_SetState(action, 3);
            break;
        case 3:
            actor->behaviorFinished = 1;
            break;
    }
}
