#include "global.h"
#include "bosses/sabata/sabata_actor_state.h"
extern const u32 gUnk_08611C5C[];
void Callback_InvokeActor(void *, u32);
void SceneActors_DispatchSubtypeHandler(struct SabataActorState *p)
{
    Callback_InvokeActor(p, gUnk_08611C5C[p->variant]);
}
