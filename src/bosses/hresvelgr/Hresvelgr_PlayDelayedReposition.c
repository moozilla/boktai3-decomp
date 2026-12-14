#include "bosses/hresvelgr/hresvelgr_travel.h"

void ActionState_Reset(struct BossActionState *);
void ActionState_AdvanceState(struct BossActionState *);
void Hresvelgr_PlayDelayedReposition(struct HresvelgrTravelActor *actor)
{
    struct BossActionState *action = &actor->action;
    Hresvelgr_SetFlags(actor, 0x1c);
    if (actor->base.actionChanged) {
        actor->base.actionChanged = 0;
        ActionState_Reset(action);
    }
    switch (action->state) {
        case 0:
            if (++action->frame > 119) {
                Hresvelgr_RefreshTarget(actor);
                actor->base.body.position = actor->target;
                actor->base.body.position.y = 0x2000;
                ActionState_AdvanceState(action);
            }
            break;
        case 1:
            actor->base.actionFinished = 1;
            break;
    }
}
