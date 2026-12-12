#include "monsters/armor/armor_part_entry.h"
void SpinningApproach_InitMotion(struct ArmorLaunchPart *);
void Armor_StartPartApproachMotion(struct ArmorLaunchPart *part)
{
    if (ArmorLaunchPart_TakeEntry(part))
        part->update = SpinningApproach_InitMotion;
}
