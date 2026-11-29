#include "global.h"
#include "monsters/sword/sword_task.h"
s32 Div(s32, s32);
void Sword_AccelerateReturnTurn(struct SwordComponent *);
void Sword_UpdateThrustRetraction(struct SwordComponent *p)
{
    p->sprite.position.x = p->origin.x + Div(p->delta.x * p->timer, 20);
    p->sprite.position.y = p->origin.y + Div(p->delta.y * p->timer, 20);
    p->sprite.position.z = p->origin.z + Div(p->delta.z * p->timer, 20);
    p->timer--;
    if (p->timer == 0) {
        p->turnSteps = 1;
        p->thrustUpdate = Sword_AccelerateReturnTurn;
    }
}
