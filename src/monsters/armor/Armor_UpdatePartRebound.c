#include "global.h"
#include "monsters/armor/armor_part_queue.h"

struct ArmorParent {
    u8 pad0[0x5C4];
    u8 activePartCount;
};
void Armor_UpdatePartRebound(struct ArmorLaunchPart *p)
{
    p->position.y += p->velocityY;
    p->velocityY -= 2;
    p->rotation += 20;
    if (++p->timer > 30) {
        struct ArmorParent *parent = p->parent;
        u32 state = 5;
        u8 one;
        p->active = 0;
        p->action = state;
        one = 1;
        p->flags |= one;
        parent->activePartCount--;
        p->update = 0;
        p->spriteFlags = (p->spriteFlags & ~512) | 1;
    }
}
