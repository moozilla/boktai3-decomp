#include "global.h"
#include "bosses/vanargand/vanargand_transient_effect.h"

void Sprite_Remove(void *);

void Vanargand_DestroyTransientEffect(struct VanargandTransientEffect *p)
{
    if (p->sprite.active != 0)
        Sprite_Remove(&p->sprite);
}
