#include "global.h"
#include "bosses/hresvelgr/offset_actor_layout.h"
static const u32 sHresvelgrPrimaryBehaviorHandlers[] = {0x819D661, 0x819D719, 0x819D2C1, 0x819D395,
                                                        0x819D4D9, 0x819D1D1, 0x819D769, 0x819D84D,
                                                        0x819D929, 0x819DAB5, 0x819DD45, 0x819E029};
void Callback_InvokeActor(void *, u32);
void Hresvelgr_SelectNextBehavior(void *);
void Hresvelgr_UpdatePrimaryBehavior(struct OffsetActor *p)
{
    p->ready = 0;
    Callback_InvokeActor(p, sHresvelgrPrimaryBehaviorHandlers[p->behavior]);
    Hresvelgr_SelectNextBehavior(p);
}
