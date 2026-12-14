#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "engine/engine.h"

void SceneActor_UpdateState31AndRestartCommand(struct Ratatosk *p)
{
    if (Ratatosk_ConsumeActionEntry(p))
        Ratatosk_SetAnimation(p, 0x1F);
    if (p->actionFinished) {
        Ratatosk_StartAction(p, 2, 0, 0);
        Trigger_ConsumePending(&p->receiver, 1);
    } else
        p->actionTimer++;
}
