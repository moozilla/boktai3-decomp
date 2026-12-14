#include "global.h"
#include "monsters/armor/armor_part_queue.h"
void Armor_RetractPartStretch(struct ArmorLaunchPart *);
void Armor_UpdatePartStretch(struct ArmorLaunchPart *p)
{
    s32 stretchX = p->stretchX, stretchY = p->stretchY;
    if (stretchX > 64) {
        stretchX += p->stretchDeltaX;
        if (stretchX < 64)
            stretchX = 64;
    }
    if (stretchY < 127) {
        stretchY += p->stretchDeltaY;
        if (stretchY > 127)
            stretchY = 127;
    }
    p->stretchX = stretchX;
    p->stretchY = stretchY;
    if (stretchY == 127) {
        p->stretchX = 64;
        p->stretchDeltaY = -16;
        p->update = Armor_RetractPartStretch;
    }
}
