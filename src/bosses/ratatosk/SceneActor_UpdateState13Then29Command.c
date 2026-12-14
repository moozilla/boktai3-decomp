#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "engine/engine.h"

void SceneActor_UpdateState13Then29Command(struct Ratatosk *p)
{
    if (Ratatosk_ConsumeActionEntry(p)) {
        Ratatosk_SetAnimation(p, 0xd);
    }
    if (p->actionFinished) {
        Ratatosk_SetAnimation(p, 0x1d);
        Trigger_ConsumePending(&p->receiver, 1);
    } else
        p->actionTimer++;
}
