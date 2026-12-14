#include "global.h"
#include "monsters/armor/armor_part_queue.h"
void Armor_BeginPartTravelToPlayer(void);
void Armor_BeginPartSpinup(struct ArmorLaunchPart *p)
{
    p->spinStep = 0;
    p->update = Armor_BeginPartTravelToPlayer;
    p->start.x = p->position.x;
    p->start.y = p->position.y;
    p->start.z = p->position.z;
}
