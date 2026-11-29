#include "global.h"
#include "bosses/sabata/sabata_actor_state.h"
extern const u32 gUnk_08611CA8[];
void Callback_InvokeActor(void *, u32);
void Sabata_RunVariantCallback(struct SabataActorState *p)
{
    Callback_InvokeActor(p, gUnk_08611CA8[p->variant]);
}
