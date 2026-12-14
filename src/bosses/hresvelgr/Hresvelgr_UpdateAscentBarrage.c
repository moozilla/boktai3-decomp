#include "global.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"

void Hresvelgr_UpdateAscentBarrage(struct HresvelgrTravelActor *actor)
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
                Hresvelgr_SetActionAnimation(self, HRESVELGR_MOVE_ASCENT);
                action->frame++;
            } else if (self->base.actionFinished)
                ActionState_AdvanceState(action);
            break;
        case 1:
            if (!action->frame) {
                Hresvelgr_SetActionAnimation(self, HRESVELGR_MOVE_BOUNDARY_BARRAGE);
                action->frame++;
            } else if (self->base.actionFinished)
                ActionState_AdvanceState(action);
            break;
        case 2:
            if (!action->frame) {
                Hresvelgr_SetActionAnimation(self, HRESVELGR_MOVE_DELAYED_REPOSITION);
                action->frame++;
            } else if (self->base.actionFinished)
                ActionState_AdvanceState(action);
            break;
        case 3:
            if (!action->frame) {
                Hresvelgr_SetActionAnimation(self, HRESVELGR_MOVE_TARGET_MOTION);
            }
            action->frame++;
            if (self->base.body.position.y <= 0x340)
                ActionState_SetState(action, 4);
            break;
        case 4:
            actor->behaviorFinished = 1;
            break;
    }
}
