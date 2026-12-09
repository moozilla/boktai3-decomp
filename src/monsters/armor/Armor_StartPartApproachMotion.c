#include "monsters/armor/armor_part_queue.h"
void SpinningApproach_InitMotion(struct ArmorLaunchPart *);
void Armor_StartPartApproachMotion(struct ArmorLaunchPart *part)
{
    if (ArmorLaunchPart_TakeQueued(part))
        part->update = SpinningApproach_InitMotion;
}
