#include "monsters/armor/armor_part_queue.h"

void SpriteColliderGroup_ActivateParts(struct ArmorLaunchGroup *p, s32 requested)
{
    s32 i;

    for (i = 0; i < p->count; i++) {
        struct ArmorLaunchState *parts = (struct ArmorLaunchState *)&p->parts[0].flags;

        if (!parts[i].active) {
            ArmorLaunchGroup_QueuePart(p, &parts[i], ARMOR_PART_ACTION_STRETCH);
            if (--requested <= 0)
                break;
        }
    }
}
