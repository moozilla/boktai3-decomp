#include "global.h"
#include "bosses/vanargand/vanargand_transient_effect.h"
#include "engine/video/render.h"

void Task_Kill(void *);

void Vanargand_UpdateTransientEffect(struct VanargandTransientEffect *p)
{
    if (!(gEnginePauseFlags & 7)) {
        p->sprite.frame = (p->timer >> 4) + 6;
        p->timer++;
        if (p->timer == 0x50) {
            p->timer = 0;
            Task_Kill(p);
        }
    }
}
