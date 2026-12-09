#include "global.h"
#include "bosses/hresvelgr/offset_actor_layout.h"
extern const u32 gHresvelgrSecondaryBehaviorHandlers[];
void Callback_InvokeActor(void *, u32);
void Hresvelgr_UpdateSecondaryBehavior(struct OffsetActor *p)
{
    p->ready = 0;
    Callback_InvokeActor(p, gHresvelgrSecondaryBehaviorHandlers[p->behavior]);
}
