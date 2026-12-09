#include "monsters/armor/armor_part_queue.h"
void Armor_BeginPartSpinup(struct ArmorLaunchPart *);
void Armor_StartPartSpinMotion(struct ArmorLaunchPart *part)
{
    if (ArmorLaunchPart_TakeQueued(part))
        part->update = Armor_BeginPartSpinup;
}
