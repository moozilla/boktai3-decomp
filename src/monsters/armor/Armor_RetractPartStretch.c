#include "global.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"
#include "monsters/armor/armor_part_queue.h"

void Armor_RetractPartStretch(struct ArmorLaunchPart *p)
{
    s32 stretch = p->stretchY;
    if (stretch > 64) {
        stretch += p->stretchDeltaY;
        if (stretch < 64)
            stretch = 64;
    }
    p->stretchY = stretch;
    if (stretch == 64) {
        gRandomIndex = (gRandomIndex + 1) & 1023;
        p->turnDirection = (*(gRandomTable + gRandomIndex) % 2) ? 1 : -1;
        ArmorLaunchPart_QueueAction(p, 1, ARMOR_PART_ACTION_ORBIT);
    }
}
