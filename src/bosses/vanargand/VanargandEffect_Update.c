#include "bosses/vanargand/vanargand_effect.h"
void VanargandEffect_Update(struct VanargandEffect *p)
{
    if (p->delay) {
        p->delay--;
        if (p->delay == 0)
            p->sprite.flags &= ~1;
    } else {
        ActorEffect_UpdateFadeFrame(p);
        VanargandEffect_UpdateLifetime(p);
    }
}
