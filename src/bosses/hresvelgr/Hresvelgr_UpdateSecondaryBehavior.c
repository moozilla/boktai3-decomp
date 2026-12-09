#include "global.h"
#include "bosses/hresvelgr/offset_actor_layout.h"
static u32 sHresvelgrSecondaryBehaviorHandlers[] = {0x819E25D, 0x819E2D5, 0x819E345,
                                                    0x819E171, 0x819E1ED, 0x819E3B5};
void Callback_InvokeActor(void *, u32);
void Hresvelgr_UpdateSecondaryBehavior(struct OffsetActor *p)
{
    p->ready = 0;
    Callback_InvokeActor(p, sHresvelgrSecondaryBehaviorHandlers[p->behavior]);
}
