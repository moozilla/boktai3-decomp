#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "engine/engine.h"

void SceneActor_UpdateState33Command(struct Ratatosk *p)
{
    if (Ratatosk_ConsumeActionEntry(p)) {
        Ratatosk_SetAnimation(p, 0x21);
    }
    if (p->actionFinished)
        Trigger_ConsumePending(&p->receiver, 1);
    else
        p->actionTimer++;
}
