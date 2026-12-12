#include "global.h"
#include "engine/engine.h"
#include "link/wireless/scene_pool.h"
#include "minigames/coffin_bike/coffin_bike.h"
void CoffinBike_UpdateRecoil(struct CoffinBike *);
static inline void SetState(struct CoffinBike *p, void (*callback)(void *))
{
    p->active = 1;
    p->update = callback;
    p->timer = 0;
}

/* Registry routine E3EE (CoffinBike): starts glove -i (default 0): active, update
   CoffinBike_UpdateRecoil, timer 0, draw flag 1. */
void CoffinBike_StartFromScript(void)
{
    s32 i = Script_GetKeywordValue('i', 0);
    struct CoffinBike *glove = (struct CoffinBike *)gParticipantActors[i];
    if (glove) {
        SetState(glove, (void (*)(void *))CoffinBike_UpdateRecoil);
        {
            struct CoffinBikeDraw *draw = &glove->draw;
            u16 one = 1;
            draw->flags |= one;
        }
    }
}
