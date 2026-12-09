#include "monsters/armor/armor_part_queue.h"
void Armor_InitPartLunge(struct ArmorLaunchPart *);
void Armor_StartPartReturnMotion(struct ArmorLaunchPart *part)
{
    if (ArmorLaunchPart_TakeQueued(part))
        part->update = Armor_InitPartLunge;
}
