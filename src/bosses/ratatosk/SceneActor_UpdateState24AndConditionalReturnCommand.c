#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "engine/engine.h"
#include "bosses/ratatosk/ratatosk.h"

void SceneActor_UpdateState24AndConditionalReturnCommand(struct Ratatosk *actor)
{
    struct Ratatosk *p = (struct Ratatosk *)actor;
    if (Ratatosk_ConsumeActionEntry(actor))
        Ratatosk_SetAnimation(actor, 0x18);
    if (actor->actionFinished) {
        if (p->stateParameter == 0)
            Ratatosk_SetAnimation(actor, 1);
        Trigger_ConsumePending(&actor->receiver, 1);
    } else
        actor->actionTimer++;
}
