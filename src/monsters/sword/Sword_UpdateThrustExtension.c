#include "global.h"
#include "monsters/sword/sword_task.h"
s32 Div(s32, s32);
void Sword_UpdateThrustRetraction(struct SwordComponent *);
void Sword_UpdateThrustExtension(struct SwordComponent *p)
{
    p->sprite.position.x = p->motion.origin.x + Div(p->motion.delta.x * p->motion.timer, 20);
    p->sprite.position.y = p->motion.origin.y + Div(p->motion.delta.y * p->motion.timer, 20);
    p->sprite.position.z = p->motion.origin.z + Div(p->motion.delta.z * p->motion.timer, 20);
    p->motion.timer++;
    if (p->motion.timer > 20)
        p->motion.thrustUpdate = Sword_UpdateThrustRetraction;
}
