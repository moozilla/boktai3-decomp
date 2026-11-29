#include "global.h"

struct VanargandPartSpriteSlot {
    u8 unknown0[4];
    u8 active;
    u8 unknown5[0x2C - 5];
};
void Sprite_Remove(void *);

void Vanargand_DestroyPartSprites(struct VanargandPartSpriteSlot *sprite)
{
    s32 i;
    for (i = 5; i >= 0; i--) {
        if (sprite->active != 0)
            Sprite_Remove(sprite);
        sprite++;
    }
}
