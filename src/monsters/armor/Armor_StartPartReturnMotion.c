#include "monsters/armor/armor_part_entry.h"
void Armor_InitPartLunge(struct ArmorLaunchPart *);
void Armor_StartPartReturnMotion(struct ArmorLaunchPart *part)
{
    if (ArmorLaunchPart_TakeEntry(part))
        part->update = Armor_InitPartLunge;
}
