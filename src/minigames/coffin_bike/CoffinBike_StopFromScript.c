#include "global.h"

#include "engine/engine.h"
#include "link/wireless/scene_pool.h"
#include "minigames/coffin_bike/coffin_bike.h"
void CoffinBike_UpdateStopping(struct CoffinBike *);
static inline void SetState(struct CoffinBike *p, void (*callback)(void *))
{
    p->active = 1;
    p->update = callback;
    p->timer = 0;
}
static inline void clearDrawFlags(struct CoffinBikeDraw *d, s32 mask)
{
    d->flags &= mask;
}
/* Registry routine (CoffinBike): glove -i (default 0) switches to update
   CoffinBike_UpdateStopping and clears draw flag 1 (counterpart of CoffinBike_StartFromScript). */
void CoffinBike_StopFromScript(void)
{
    s32 i = Script_GetKeywordValue('i', 0);
    struct CoffinBike *glove = gParticipantActors[i];
    if (glove) {
        SetState(glove, (void (*)(void *))CoffinBike_UpdateStopping);
        clearDrawFlags(&glove->draw, ~1);
    }
}
