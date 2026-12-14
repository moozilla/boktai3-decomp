#include "global.h"
#include "monsters/armor/armor_part_queue.h"
void Armor_UpdatePartBobbing(struct ArmorLaunchPart *p)
{
    if ((p->frameCounter & 3) == 0)
        p->velocityY += p->unknownFA;
    p->frameCounter -= 1;
    if (p->frameCounter == 0) {
        p->unknownFA = -p->unknownFA;
        p->frameCounter = 0x28;
    }
    p->position.y += p->velocityY;
}
