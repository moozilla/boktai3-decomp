#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "engine/engine.h"

void SceneActor_UpdateState28AndReturnCommand(struct Ratatosk *p)
{
    if (Ratatosk_ConsumeActionEntry(p)) {
        Ratatosk_SetAnimation(p, 0x1c);
    }
    if (p->actionFinished) {
        Ratatosk_SetAnimation(p, 1);
        Trigger_ConsumePending(&p->receiver, 1);
    } else
        p->actionTimer++;
}
