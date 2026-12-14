#include "global.h"
#include "monsters/armor/armor_part_queue.h"
s32 Div(s32, s32);
void Armor_AcceleratePartReturnTurn(struct ArmorLaunchPart *);
void Armor_UpdatePartRetraction(struct ArmorLaunchPart *p)
{
    p->position.x = p->start.x + Div(p->delta.x * p->timer, 20);
    p->position.y = p->start.y + Div(p->delta.y * p->timer, 20);
    p->position.z = p->start.z + Div(p->delta.z * p->timer, 20);
    p->timer--;
    if (p->timer == 0) {
        p->done = 1;
        p->update = Armor_AcceleratePartReturnTurn;
    }
}
