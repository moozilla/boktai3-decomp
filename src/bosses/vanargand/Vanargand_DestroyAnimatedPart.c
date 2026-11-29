#include "global.h"

struct VanargandAnimatedPart {
    u8 animation[0xA8];
    u8 sprite[4];
    u8 spriteActive;
};
void Anim_Remove(void *);
void Sprite_Remove(void *);

void Vanargand_DestroyAnimatedPart(struct VanargandAnimatedPart *p)
{
    Anim_Remove(p);
    if (p->spriteActive != 0)
        Sprite_Remove(p->sprite);
}
