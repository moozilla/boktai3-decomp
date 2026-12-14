#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "engine/engine.h"

void SceneActor_UpdateState30AndRestartCommand(struct Ratatosk *p)
{
    if (Ratatosk_ConsumeActionEntry(p)) {
        Ratatosk_SetAnimation(p, 0x1E);
        Trigger_ConsumePending(&p->receiver, 1);
    }
    if (p->actionFinished) {
        Ratatosk_StartAction(p, 2, 0, 1);
        Trigger_ConsumePending(&p->receiver, 1);
    } else
        p->actionTimer++;
}
