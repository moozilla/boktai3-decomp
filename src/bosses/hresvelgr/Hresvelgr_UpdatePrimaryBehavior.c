#include "global.h"
#include "bosses/hresvelgr/offset_actor_layout.h"
extern const u32 gHresvelgrPrimaryBehaviorHandlers[];
void Callback_InvokeActor(void *, u32);
void Hresvelgr_SelectNextBehavior(void *);
void Hresvelgr_UpdatePrimaryBehavior(struct OffsetActor *p)
{
    p->ready = 0;
    Callback_InvokeActor(p, gHresvelgrPrimaryBehaviorHandlers[p->behavior]);
    Hresvelgr_SelectNextBehavior(p);
}
