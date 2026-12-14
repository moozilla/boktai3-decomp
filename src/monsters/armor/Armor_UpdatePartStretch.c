#include "global.h"
#include "monsters/armor/armor_part_queue.h"
void Armor_RetractPartStretch(struct ArmorLaunchPart *);
void Armor_UpdatePartStretch(struct ArmorLaunchPart *p)
{
    s32 a = p->stretchX, b = p->stretchY;
    if (a > 64) {
        a += p->stretchDeltaX;
        if (a < 64)
            a = 64;
    }
    if (b < 127) {
        b += p->stretchDeltaY;
        if (b > 127)
            b = 127;
    }
    p->stretchX = a;
    p->stretchY = b;
    if (b == 127) {
        p->stretchX = 64;
        p->stretchDeltaY = -16;
        p->update = Armor_RetractPartStretch;
    }
}
