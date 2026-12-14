#include "global.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"

u32 TetherActor_GetRequestStatus(void);
void Hresvelgr_UpdateTetherSequence(struct HresvelgrTravelActor *actor)
{
    struct HresvelgrTravelActor *self = actor;
    struct BossActionState *action = &actor->behavior;
    if (Hresvelgr_EnterVulnerableBehavior(actor)) {
        ActionState_Reset(action);
        ActionState_SetState(action, 0);
    }
    switch (action->state) {
        case 0:
            if (!action->frame) {
                Hresvelgr_SetActionAnimation(self, HRESVELGR_MOVE_SIDE_TARGET);
                action->frame++;
            } else if (self->base.actionFinished)
                ActionState_AdvanceState(action);
            break;
        case 1:
            if (!action->frame) {
                Hresvelgr_SetActionAnimation(self, HRESVELGR_MOVE_DIRECTIONAL);
                action->frame++;
            } else if (self->base.actionFinished)
                ActionState_AdvanceState(action);
            break;
        case 2:
            if (!action->frame) {
                Hresvelgr_SetActionAnimation(self, HRESVELGR_MOVE_FACING_ACTION);
                action->frame++;
            } else if (self->base.actionFinished || TetherActor_GetRequestStatus())
                ActionState_SetState(action, 4);
            break;
        case 3:
            if (!action->frame) {
                Hresvelgr_SetActionAnimation(self, HRESVELGR_MOVE_TARGETED_TRAVEL);
                action->frame++;
            } else if (self->base.actionFinished)
                ActionState_AdvanceState(action);
            break;
        case 4:
            actor->behaviorFinished = 1;
            break;
    }
}
