#include "bosses/hresvelgr/hresvelgr_travel.h"

void ActionState_Reset(struct BossActionState *);
void ActionState_AdvanceState(struct BossActionState *);
void Hresvelgr_PlayDelayedReposition(struct HresvelgrTravelActor *actor)
{
    struct BossActionState *action = &actor->action;
    Hresvelgr_SetFlags(actor, 0x1c);
    if (actor->changed) {
        actor->changed = 0;
        ActionState_Reset(action);
    }
    switch (action->state) {
        case 0:
            if (++action->frame > 119) {
                Hresvelgr_RefreshTarget(actor);
                actor->body.position = actor->target;
                actor->body.position.y = 0x2000;
                ActionState_AdvanceState(action);
            }
            break;
        case 1:
            actor->finished = 1;
            break;
    }
}
