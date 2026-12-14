#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "engine/engine.h"

void SceneActor_UpdateState2Command(struct Ratatosk *p)
{
    if (Ratatosk_ConsumeActionEntry(p)) {
        Ratatosk_SetAnimation(p, 0x2);
        Trigger_ConsumePending(&p->receiver, 1);
    }
    p->actionTimer++;
}
